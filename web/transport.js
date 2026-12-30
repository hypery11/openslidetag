import { XT_SERVICE, XT_WRITE, XT_NOTIFY, commandFrame, u32be, pageFrames } from "./protocol.js";

export const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));
export const success = reply => reply?.length >= 8 && reply[7] === 0xff;
const hex = bytes => [...bytes].map(b => b.toString(16).padStart(2, "0")).join(" ").toUpperCase();

export class TransferError extends Error {}

// A connection owns its notification listener and its pending reply. Never
// continue an interrupted transfer on another device, even after reconnect.
export class TagLink {
  constructor(log, onLoss) {
    this.log = log;
    this.onLoss = onLoss;
    this.session = null;
  }

  async connect() {
    const device = await navigator.bluetooth.requestDevice({
      acceptAllDevices: true,
      optionalServices: [XT_SERVICE, "battery_service", "device_information"],
    });
    const s = { device };
    s.lost = () => {
      if (this.session !== s) return;
      this.disconnect();
      this.onLoss();
    };
    s.received = event => {
      if (this.session !== s) return;
      const v = event.target.value;
      const bytes = new Uint8Array(v.buffer, v.byteOffset, v.byteLength).slice();
      this.log(null, { raw: hex(bytes) }, "rx");
      if (s.pending && bytes.length >= 7 && bytes[6] === s.pending.opcode) s.pending.finish(bytes);
    };
    this.session = s;
    device.addEventListener("gattserverdisconnected", s.lost);
    try {
      const server = await device.gatt.connect();
      const service = await server.getPrimaryService(XT_SERVICE);
      s.write = await service.getCharacteristic(XT_WRITE);
      s.fast = !!s.write.properties?.writeWithoutResponse;
      s.notify = await service.getCharacteristic(XT_NOTIFY);
      await s.notify.startNotifications();
      this.check(s);
      s.notify.addEventListener("characteristicvaluechanged", s.received);
      this.log(s.fast ? "writeFast" : "writeAck");
      return device.name || "SlideTag";
    } catch (err) {
      if (this.session === s) this.disconnect();
      throw err;
    }
  }

  disconnect() {
    const s = this.session;
    if (!s) return;
    this.session = null;
    s.pending?.finish(null);
    s.notify?.removeEventListener("characteristicvaluechanged", s.received);
    s.device.removeEventListener("gattserverdisconnected", s.lost);
    if (s.device.gatt?.connected) s.device.gatt.disconnect();
  }

  check(s) {
    if (!s || s !== this.session || !s.device.gatt?.connected) throw new TransferError("linkLost");
  }

  async write(s, bytes) {
    this.check(s);
    if (s.fast) await s.write.writeValueWithoutResponse(bytes);
    else await s.write.writeValueWithResponse(bytes);
    this.check(s);
  }

  async command(opcode, params = new Uint8Array(), timeout = 6000) {
    const s = this.session;
    this.check(s);
    if (s.pending) throw new TransferError("oneAtATime");
    const frame = commandFrame(opcode, params);
    this.log(null, { raw: hex(frame) }, "tx");
    const reply = new Promise(resolve => {
      const timer = setTimeout(() => finish(null), timeout);
      const finish = value => {
        clearTimeout(timer);
        s.pending = null;
        resolve(value);
      };
      s.pending = { opcode, finish };
    });
    try {
      await this.write(s, frame);
      const response = await reply;
      this.check(s);
      return response;
    } finally {
      s.pending?.finish(null);
    }
  }

  async upload(data, slot, settings, progress) {
    const s = this.session;
    const prep = new Uint8Array(13);
    prep.set(u32be(data.length));
    prep[12] = slot;
    if (!success(await this.command(0x01, prep, 8000))) throw new TransferError("notReady");

    const pages = pageFrames(data);
    const total = pages.reduce((n, page) => n + page.length, 0);
    const start = performance.now();
    let done = 0, chunk = 244;
    for (const page of pages) {
      for (let attempt = 0; attempt < 2; attempt++) {
        try {
          for (let pos = 0; pos < page.length;) {
            const bytes = page.subarray(pos, pos + chunk);
            try {
              await this.write(s, bytes);
              pos += bytes.length;
            } catch (error) {
              this.check(s);
              if (chunk === 100) throw error;
              chunk = chunk === 244 ? 180 : 100;
              this.log("smaller", { chunk }, "error");
              continue;
            }
            await sleep(settings.pace);
          }
          break;
        } catch (error) {
          this.check(s);
          if (attempt) throw error;
          this.log("retry", {}, "error");
          await sleep(300);
        }
      }
      done += page.length;
      progress(Math.round(done / total * 90));
    }
    this.log("bytesSent", { bytes: total, secs: ((performance.now() - start) / 1000).toFixed(1) });
    await sleep(800);
    this.check(s);
    const conf = slotParams(settings.mode, 1, slot, settings.interval, settings.target);
    if (!success(await this.command(0x1b, conf, 10000))) throw new TransferError("ambiguous");
    progress(100);
  }
}

export function slotParams(mode, action, slot, interval = 0, target = 0) {
  const params = new Uint8Array(12);
  params.set([mode, action, slot, interval]);
  params.set(u32be(Math.floor(Date.now() / 1000)), 4);
  params.set(u32be(target), 8);
  return params;
}
