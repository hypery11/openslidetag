// OpenSlideTag web console — Web Bluetooth control for XT-protocol e-ink tags.
// Protocol ported from tools/xte_protocol.py (clean-room interop with your own device).

const XT_SERVICE = "00002760-08c2-11e1-9073-0e8ac72e1001";
const XT_WRITE = "00002760-08c2-11e1-9073-0e8ac72e0001";
const XT_NOTIFY = "00002760-08c2-11e1-9073-0e8ac72e0002";
const W = 240, H = 240;
const PALETTE = [[0,0,0],[255,255,255],[240,200,40],[200,30,30],[30,60,180],[40,160,80]];
const XT_INDEX = [0, 1, 2, 3, 5, 6]; // palette position -> device nibble
const PAGE_PAYLOAD = 1211;

const $ = (id) => document.getElementById(id);
const logEl = $("log");
function log(msg, cls = "") {
  const li = document.createElement("li");
  if (cls) li.className = cls;
  li.textContent = `${new Date().toLocaleTimeString()} ${msg}`;
  logEl.prepend(li);
}
const hex = (bytes) => [...bytes].map((b) => b.toString(16).padStart(2, "0").toUpperCase()).join(" ");
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// ---------- i18n (static UI strings; device logs stay as-is) ----------
const I18N = {
  zh: {
    tagline: "網頁控制台 — 不用裝 App，用 Chrome 的 Web Bluetooth 直接控制你的 SlideTag。",
    connect: "連線到 SlideTag", disconnect: "斷線", notConnected: "未連線", connected: "已連線",
    hintBar: "使用前先按一下 SlideTag 背面按鈕喚醒它，並把手機藍牙關掉避免搶連。需要 Chrome / Edge（桌機或 Android），網址要是 localhost 或 https。",
    hUpload: "傳圖", hQuick: "快速產生", hPreview: "預覽（240 × 240 六色）", hDevice: "裝置功能", hLog: "紀錄", hCard: "文字卡",
    pSix: "六色塊", pV: "紅直條", pH: "藍橫條", pCheck: "黑白棋盤",
    fTime: "時間同步", fRing: "找裝置（響鈴）", fRefresh: "立即刷新畫面", fSeq: "輪播：順序", fRandom: "輪播：隨機",
    fShow: "顯示目前槽位", fDelete: "刪除目前槽位", fAwakeOff: "維持喚醒：關", fAwakeOn: "維持喚醒：開", fRestart: "重新啟動裝置",
    btnPreview: "轉成六色預覽", btnUpload: "上傳到裝置", btnCard: "產生文字卡預覽", btnBatch: "批次上傳（多張）",
  },
  en: {
    tagline: "Web console — control your SlideTag from Chrome via Web Bluetooth. No app to install.",
    connect: "Connect to SlideTag", disconnect: "Disconnect", notConnected: "Not connected", connected: "Connected",
    hintBar: "Wake the tag first (press the button on its back) and turn off your phone's Bluetooth so it doesn't grab the connection. Use Chrome / Edge (desktop or Android) on localhost or https.",
    hUpload: "Upload image", hQuick: "Quick generate", hPreview: "Preview (240 × 240, 6 colors)", hDevice: "Device functions", hLog: "Log", hCard: "Text card",
    pSix: "Six colors", pV: "Red stripes", pH: "Blue stripes", pCheck: "Checkerboard",
    fTime: "Sync time", fRing: "Find device (ring)", fRefresh: "Refresh screen now", fSeq: "Slideshow: sequential", fRandom: "Slideshow: random",
    fShow: "Show current slot", fDelete: "Delete current slot", fAwakeOff: "Keep awake: off", fAwakeOn: "Keep awake: on", fRestart: "Restart device",
    btnPreview: "Convert to 6-color preview", btnUpload: "Upload to device", btnCard: "Generate text card preview", btnBatch: "Batch upload (multiple)",
  },
};
let lang = localStorage.getItem("ost-lang") || "zh";
function applyLang(l) {
  lang = l;
  localStorage.setItem("ost-lang", l);
  document.documentElement.lang = l === "en" ? "en" : "zh-Hant";
  for (const el of document.querySelectorAll("[data-i18n]")) {
    const v = I18N[l][el.dataset.i18n];
    if (v) el.textContent = v;
  }
  $("btnLang").textContent = l === "en" ? "中文" : "EN";
  if (typeof setConnected === "function") setConnected(!!writeChar);
}
$("btnLang").addEventListener("click", () => applyLang(lang === "en" ? "zh" : "en"));

// ---------- XTE framing (mirror of tools/xte_protocol.py) ----------
function u32be(n) {
  const b = new Uint8Array(4);
  new DataView(b.buffer).setUint32(0, n >>> 0, false);
  return b;
}
function commandFrame(opcode, params = new Uint8Array(0)) {
  const size = 7 + params.length;
  const f = new Uint8Array(size);
  f.set([0x58, 0x54, 0x45], 0); // "XTE"
  f[3] = 1; f[4] = size; f[6] = opcode & 0xff;
  f.set(params, 7);
  let sum = 0; for (let i = 6; i < size; i++) sum += f[i];
  f[5] = sum & 0xff;
  return f;
}
function pageFrames(data) {
  const total = Math.ceil(data.length / PAGE_PAYLOAD);
  const out = [];
  for (let idx = 0; idx < total; idx++) {
    const chunk = data.subarray(idx * PAGE_PAYLOAD, (idx + 1) * PAGE_PAYLOAD);
    const f = new Uint8Array(9 + chunk.length);
    f.set([0x58, 0x54, 0x45], 0);
    f[3] = 2;
    new DataView(f.buffer).setUint16(4, f.length, false);
    f[7] = total; f[8] = idx;
    f.set(chunk, 9);
    let sum = 0; for (let i = 7; i < f.length; i++) sum += f[i];
    f[6] = sum & 0xff;
    out.push(f);
  }
  return out;
}
function packSixColor(indices) {
  const paddedW = Math.ceil(W / 4) * 4;
  const body = new Uint8Array(((paddedW * H) + 1) >> 1);
  let pos = 0;
  for (let y = 0; y < H; y++) {
    for (let x = 0; x < paddedW; x += 2) {
      const hi = x < W ? indices[y * W + x] & 0xf : 0;
      const lo = x + 1 < W ? indices[y * W + x + 1] & 0xf : 0;
      body[pos++] = (hi << 4) | lo;
    }
  }
  return body;
}
function rleHalf(data, half) {
  const mid = data.length >> 1;
  const start = half === 0 ? 0 : mid, end = half === 0 ? mid : data.length;
  const out = [];
  let i = start;
  while (i < end) {
    const val = data[i];
    let j = i + 1;
    while (j < end && data[j] === val) j++;
    let run = j - i;
    while (run > 255) { out.push(255, val); run -= 255; }
    if (run > 0) out.push(run === 255 ? 255 : run, val);
    i = j;
  }
  return Uint8Array.from(out);
}
function buildXtekImage(body) {
  let payload = body, flag = 0;
  const rle0 = rleHalf(body, 0), rle1 = rleHalf(body, 1);
  const rle = new Uint8Array(rle0.length + rle1.length);
  rle.set(rle0, 0); rle.set(rle1, rle0.length);
  if (rle.length <= body.length) { payload = rle; flag = 1; }
  const parts = [];
  const head = new Uint8Array(17);
  head.set([0x58, 0x54, 0x45, 0x4b], 0); // "XTEK"
  head[12] = 1; // file_type=image
  parts.push(head, new Uint8Array(8), u32be(W), u32be(H), Uint8Array.of(flag), u32be(payload.length), payload);
  let total = 0; for (const p of parts) total += p.length;
  const out = new Uint8Array(total);
  let off = 0; for (const p of parts) { out.set(p, off); off += p.length; }
  const dv = new DataView(out.buffer);
  dv.setUint32(8, total, false);
  dv.setUint32(13, 17, false); // header_offset
  let sum = 0; for (let i = 12; i < total; i++) sum = (sum + out[i]) >>> 0;
  dv.setUint32(4, sum, false);
  return out;
}

// ---------- BLE state ----------
let device = null, writeChar = null, notifyChar = null, useWithoutResponse = true;
async function writeRaw(bytes) {
  if (useWithoutResponse) await writeChar.writeValueWithoutResponse(bytes);
  else await writeChar.writeValueWithResponse(bytes);
}
const waiters = []; // {opcode, resolve}
function onNotify(event) {
  const v = event.target.value;
  const bytes = new Uint8Array(v.buffer, v.byteOffset, v.byteLength);
  log(`<< ${hex(bytes)}`, "rx");
  for (let i = waiters.length - 1; i >= 0; i--) {
    if (bytes.length >= 7 && bytes[6] === waiters[i].opcode) {
      waiters[i].resolve(bytes);
      waiters.splice(i, 1);
    }
  }
}
const isOk = (resp) => !!resp && resp.length >= 8 && resp[7] === 0xff;
function waitResponse(opcode, timeoutMs) {
  return new Promise((resolve) => {
    const w = { opcode, resolve };
    waiters.push(w);
    setTimeout(() => {
      const i = waiters.indexOf(w);
      if (i >= 0) { waiters.splice(i, 1); resolve(null); }
    }, timeoutMs);
  });
}
async function sendCmd(opcode, params = new Uint8Array(0), timeoutMs = 6000) {
  if (!writeChar) throw new Error("尚未連線");
  const frame = commandFrame(opcode, params);
  log(`>> op=0x${opcode.toString(16).padStart(2, "0")} ${hex(frame)}`, "tx");
  const pending = waitResponse(opcode, timeoutMs);
  await writeRaw(frame);
  return pending;
}
function setConnected(on) {
  $("connState").textContent = on ? `${I18N[lang].connected}：${device?.name || device?.id || ""}` : I18N[lang].notConnected;
  $("connState").classList.toggle("on", on);
  $("btnConnect").disabled = on;
  $("btnDisconnect").disabled = !on;
  for (const id of ["btnTimeSync","btnRing","btnRefresh","btnSeq","btnRandom","btnShowSlot","btnDeleteSlot","btnKeepAwake","btnRestart","btnUpload","btnBatch"]) {
    $(id).disabled = !on;
  }
}
$("btnConnect").addEventListener("click", async () => {
  try {
    if (!navigator.bluetooth) throw new Error("此瀏覽器沒有 Web Bluetooth，請用 Chrome/Edge。");
    device = await navigator.bluetooth.requestDevice({
      acceptAllDevices: true,
      optionalServices: [XT_SERVICE, "battery_service", "device_information"],
    });
    device.addEventListener("gattserverdisconnected", () => { setConnected(false); log("裝置已斷線"); });
    const server = await device.gatt.connect();
    const svc = await server.getPrimaryService(XT_SERVICE);
    writeChar = await svc.getCharacteristic(XT_WRITE);
    useWithoutResponse = !!writeChar.properties?.writeWithoutResponse;
    log(`寫入模式：${useWithoutResponse ? "without-response（快）" : "with-response"}`);
    notifyChar = await svc.getCharacteristic(XT_NOTIFY);
    await notifyChar.startNotifications();
    notifyChar.addEventListener("characteristicvaluechanged", onNotify);
    setConnected(true);
    log(`已連線 ${device.name || ""}，通知已訂閱。先按裝置按鈕喚醒可提高成功率。`);
    toast("已連線到 SlideTag");
  } catch (e) {
    log(`連線失敗：${e.message}`, "err");
  }
});
$("btnDisconnect").addEventListener("click", () => {
  if (device?.gatt?.connected) device.gatt.disconnect();
  setConnected(false);
});

// ---------- Image conversion (mirror of tools/eink_convert.py) ----------
let currentIndices = null; // XT nibble indices, length W*H
function nearestPalette(r, g, b) {
  let best = 0, bestD = Infinity;
  for (let i = 0; i < PALETTE.length; i++) {
    const [pr, pg, pb] = PALETTE[i];
    const d = (r - pr) ** 2 + (g - pg) ** 2 + (b - pb) ** 2;
    if (d < bestD) { best = i; bestD = d; }
  }
  return best;
}
function convertCanvas(src, dither) {
  // center-crop square, resize to 240x240
  const s = Math.min(src.width, src.height);
  const work = document.createElement("canvas");
  work.width = W; work.height = H;
  const ctx = work.getContext("2d", { willReadFrequently: true });
  ctx.drawImage(src, (src.width - s) / 2, (src.height - s) / 2, s, s, 0, 0, W, H);
  const img = ctx.getImageData(0, 0, W, H);
  const px = new Float32Array(img.data.length);
  px.set(img.data);
  const indices = new Uint8Array(W * H);
  for (let y = 0; y < H; y++) {
    for (let x = 0; x < W; x++) {
      const o = (y * W + x) * 4;
      const r = Math.max(0, Math.min(255, Math.round(px[o])));
      const g = Math.max(0, Math.min(255, Math.round(px[o + 1])));
      const b = Math.max(0, Math.min(255, Math.round(px[o + 2])));
      let pi = nearestPalette(r, g, b);
      if (!dither && Math.max(r, g, b) - Math.min(r, g, b) < 24) {
        // near-gray (text/QR anti-aliasing): snap to black/white, not a color
        pi = (r + g + b) / 3 >= 128 ? 1 : 0;
      }
      indices[y * W + x] = XT_INDEX[pi];
      if (dither) {
        const [pr, pg, pb] = PALETTE[pi];
        const er = r - pr, eg = g - pg, eb = b - pb;
        for (const [dx, dy, wgt] of [[1,0,7/16],[-1,1,3/16],[0,1,5/16],[1,1,1/16]]) {
          const nx = x + dx, ny = y + dy;
          if (nx >= 0 && nx < W && ny < H) {
            const no = (ny * W + nx) * 4;
            px[no] += er * wgt; px[no + 1] += eg * wgt; px[no + 2] += eb * wgt;
          }
        }
      }
    }
  }
  return indices;
}
const REV = { 0:0, 1:1, 2:2, 3:3, 5:4, 6:5 }; // XT nibble -> palette position
function drawPreview(indices) {
  const canvas = $("previewCanvas");
  const ctx = canvas.getContext("2d");
  const img = ctx.createImageData(W, H);
  for (let i = 0; i < W * H; i++) {
    const [r, g, b] = PALETTE[REV[indices[i]] ?? 0];
    img.data[i * 4] = r; img.data[i * 4 + 1] = g; img.data[i * 4 + 2] = b; img.data[i * 4 + 3] = 255;
  }
  ctx.putImageData(img, 0, 0);
  currentIndices = indices;
  const xtekLen = buildXtekImage(packSixColor(indices)).length;
  const pages = Math.max(1, Math.ceil(xtekLen / PAGE_PAYLOAD));
  const est = Math.max(2, Math.round(xtekLen / 9000));
  $("previewInfo").textContent = `預覽已產生：XTEK ${(xtekLen / 1024).toFixed(1)} KB、${pages} 頁，預估傳輸約 ${est} 秒（不含電子紙刷新約 30 秒）。`;
  $("btnUpload").disabled = !writeChar;
}
function makeCanvas(draw) {
  const c = document.createElement("canvas");
  c.width = 480; c.height = 480;
  draw(c.getContext("2d"), 480);
  return c;
}
const PATTERNS = {
  sixcolor: (d, s) => {
    const cols = ["#000000", "#ffffff", "#f0c828", "#c81e1e", "#1e3cb4", "#28a050"];
    const w = s / 3, h = s / 2;
    cols.forEach((c, i) => { d.fillStyle = c; d.fillRect((i % 3) * w, Math.floor(i / 3) * h, w, h); });
  },
  stripes_v: (d, s) => { d.fillStyle = "#fff"; d.fillRect(0, 0, s, s); d.fillStyle = "#c81e1e"; for (let x = 0; x < s; x += 60) d.fillRect(x, 0, 30, s); },
  stripes_h: (d, s) => { d.fillStyle = "#fff"; d.fillRect(0, 0, s, s); d.fillStyle = "#1e3cb4"; for (let y = 0; y < s; y += 60) d.fillRect(0, y, s, 30); },
  checker: (d, s) => { for (let yy = 0; yy < 8; yy++) for (let xx = 0; xx < 8; xx++) { d.fillStyle = (xx + yy) % 2 ? "#fff" : "#000"; d.fillRect(xx * 60, yy * 60, 60, 60); } },
};
document.querySelectorAll("[data-pattern]").forEach((btn) => {
  btn.addEventListener("click", () => {
    drawPreview(convertCanvas(makeCanvas(PATTERNS[btn.dataset.pattern]), false));
    log(`已產生測試圖 ${btn.dataset.pattern}`);
  });
});
$("btnCard").addEventListener("click", () => {
  const lines = [$("cardTitle").value, $("cardLine1").value, $("cardLine2").value, $("cardLine3").value];
  const c = makeCanvas((d, s) => {
    d.fillStyle = "#fff"; d.fillRect(0, 0, s, s);
    d.fillStyle = "#000";
    d.font = "bold 52px sans-serif";
    d.fillText(lines[0] || "", 32, 110);
    d.font = "38px sans-serif";
    lines.slice(1).forEach((ln, i) => d.fillText(ln || "", 32, 210 + i * 84));
  });
  drawPreview(convertCanvas(c, false));
  log("已產生文字卡預覽");
});
let loadedImage = null;
let selectedFiles = [];
$("fileInput").addEventListener("change", async (e) => {
  selectedFiles = [...(e.target.files || [])];
  const file = selectedFiles[0];
  if (!file) return;
  if (selectedFiles.length > 1) log(`已選 ${selectedFiles.length} 張，可用「批次上傳」依槽位遞增送出。`);
  const url = URL.createObjectURL(file);
  loadedImage = new Image();
  loadedImage.onload = () => { $("btnPreview").disabled = false; log(`已載入圖片 ${file.name}，按「轉成六色預覽」。`); };
  loadedImage.onerror = () => log("圖片載入失敗", "err");
  loadedImage.src = url;
});
function loadFileImage(file) {
  return new Promise((resolve, reject) => {
    const url = URL.createObjectURL(file);
    const img = new Image();
    img.onload = () => resolve(img);
    img.onerror = reject;
    img.src = url;
  });
}
$("btnBatch").addEventListener("click", async () => {
  if (!writeChar) { log("先連線再批次上傳", "err"); return; }
  if (!selectedFiles.length) { log("先選擇圖片檔案", "err"); return; }
  const startSlot = Number($("slotSelect").value);
  const dither = $("ditherCheck").checked;
  let done = 0;
  for (let i = 0; i < selectedFiles.length; i++) {
    const slot = startSlot + i;
    if (slot > 11) { log(`槽位已滿，停在第 ${i + 1} 張`, "err"); break; }
    try {
      const img = await loadFileImage(selectedFiles[i]);
      drawPreview(convertCanvas(img, dither));
      const ok = await uploadIndices(currentIndices, slot);
      if (!ok) { log(`第 ${i + 1} 張（槽位 ${slot}）未成功，停止批次`, "err"); break; }
      done++;
      toast(`批次 ${done}/${selectedFiles.length} 已上傳（槽位 ${slot}）`);
      await sleep(1000);
    } catch (err) {
      log(`批次第 ${i + 1} 張失敗：${err.message}`, "err");
      break;
    }
  }
  log(`批次完成：${done}/${selectedFiles.length} 張`);
});
$("btnPreview").addEventListener("click", () => {
  if (!loadedImage) return;
  drawPreview(convertCanvas(loadedImage, $("ditherCheck").checked));
  log("已轉成六色預覽");
});
function loadImageBlob(blob, name) {
  const url = URL.createObjectURL(blob);
  loadedImage = new Image();
  loadedImage.onload = () => {
    $("btnPreview").disabled = false;
    drawPreview(convertCanvas(loadedImage, $("ditherCheck").checked));
    log(`已載入圖片 ${name} 並產生預覽`);
  };
  loadedImage.onerror = () => log("圖片載入失敗", "err");
  loadedImage.src = url;
}
const dropZone = $("previewCanvas");
dropZone.addEventListener("dragover", (e) => { e.preventDefault(); dropZone.classList.add("dragover"); });
dropZone.addEventListener("dragleave", () => dropZone.classList.remove("dragover"));
dropZone.addEventListener("drop", (e) => {
  e.preventDefault(); dropZone.classList.remove("dragover");
  const f = e.dataTransfer?.files?.[0];
  if (f) loadImageBlob(f, f.name);
});
document.addEventListener("paste", (e) => {
  const item = [...(e.clipboardData?.items || [])].find((i) => i.type.startsWith("image/"));
  if (item) loadImageBlob(item.getAsFile(), "剪貼簿圖片");
});

// slot options 0..11 (+ clickable tiles kept in sync)
const tilesBox = $("slotTiles");
function syncTiles() {
  const cur = $("slotSelect").value;
  for (const b of tilesBox.children) b.classList.toggle("active", b.dataset.slot === cur);
}
for (let i = 0; i < 12; i++) {
  const o = document.createElement("option");
  o.value = String(i); o.textContent = `槽位 ${i}`;
  $("slotSelect").appendChild(o);
  const t = document.createElement("button");
  t.type = "button"; t.textContent = String(i); t.dataset.slot = String(i);
  t.title = `槽位 ${i}`;
  t.addEventListener("click", () => { $("slotSelect").value = String(i); syncTiles(); });
  tilesBox.appendChild(t);
}
$("slotSelect").addEventListener("change", syncTiles);
syncTiles();
let toastTimer = null;
function toast(msg) {
  const el = $("toast");
  el.textContent = msg;
  el.hidden = false;
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { el.hidden = true; }, 6000);
}

// ---------- Upload flow (mirror of tools/send_photo.py) ----------
async function uploadIndices(indices, slotOverride = null) {
  const slot = slotOverride ?? Number($("slotSelect").value);
  const mode = Number($("modeSelect").value);
  const interval = Number($("intervalSelect").value);
  let target = 0;
  if (mode === 5) {
    const v = $("targetInput").value;
    if (!v) { log("倒數模式需要目標時間", "err"); return; }
    target = Math.floor(new Date(v).getTime() / 1000);
  }
  const xtek = buildXtekImage(packSixColor(indices));
  const pages = pageFrames(xtek);
  log(`XTEK ${xtek.length} bytes，${pages.length} 頁，槽位 ${slot}，模式 ${mode}`);
  const prep = new Uint8Array(13);
  prep.set(u32be(xtek.length), 0); prep.set(u32be(0), 4); prep.set(u32be(0), 8); prep[12] = slot;
  let resp = await sendCmd(0x01, prep, 8000);
  if (!isOk(resp)) { log("準備槽位未收到成功回應，取消上傳", "err"); return false; }
  const bar = $("upProgress");
  bar.hidden = false; bar.value = 0;
  const totalBytes = pages.reduce((a, p) => a + p.length, 0);
  let doneBytes = 0, chunk = 244; // device negotiates MTU 247; shrink on error
  const t0 = performance.now();
  for (const fr of pages) {
    let pageOk = false;
    for (let attempt = 0; attempt < 2 && !pageOk; attempt++) {
      let i = 0, sentThisPage = 0;
      try {
        while (i < fr.length) {
          const part = fr.subarray(i, i + chunk);
          try {
            await writeRaw(part);
            i += part.length;
            sentThisPage += part.length;
          } catch (e) {
            if (chunk > 100) { chunk = chunk === 244 ? 180 : 100; log(`寫入被拒，降速分片改 ${chunk} bytes 重試`, "err"); continue; }
            throw e;
          }
          await sleep(Number($("paceSelect").value || 8));
        }
        doneBytes += sentThisPage;
        pageOk = true;
      } catch (e) {
        if (attempt === 0) { log("本頁傳送失敗，整頁重送一次", "err"); await sleep(300); }
        else throw e;
      }
    }
    bar.value = Math.round((doneBytes / totalBytes) * 90);
  }
  const secs = ((performance.now() - t0) / 1000).toFixed(1);
  log(`資料頁已送完：${totalBytes} bytes / ${secs}s（約 ${Math.round(totalBytes / Math.max(0.1, (performance.now() - t0) / 1000))} B/s，分片 ${chunk}），送出確認…`);
  await sleep(800);
  const conf = new Uint8Array(12);
  conf.set([mode, 1, slot, interval], 0);
  conf.set(u32be(Math.floor(Date.now() / 1000)), 4);
  conf.set(u32be(target), 8);
  resp = await sendCmd(0x1b, conf, 10000);
  bar.value = 100;
  if (isOk(resp)) { log("上傳成功（0x1B/FF）。電子紙約 30 秒後刷新，請看螢幕。"); toast(`已上傳到槽位 ${slot}，約 30 秒後看裝置螢幕`); }
  else { log("確認回應不明確，請看裝置螢幕是否更新。", "err"); toast("上傳回應不明確，請看裝置螢幕"); }
  return isOk(resp);
}
$("btnUpload").addEventListener("click", async () => {
  if (!currentIndices) { log("先產生預覽再上傳", "err"); return; }
  try { await uploadIndices(currentIndices); }
  catch (e) { log(`上傳失敗：${e.message}`, "err"); }
});

// ---------- Device functions ----------
$("btnTimeSync").addEventListener("click", async () => {
  const resp = await sendCmd(0x07, u32be(Math.floor(Date.now() / 1000)));
  log(isOk(resp) ? "時間同步成功" : "時間同步無明確回應", isOk(resp) ? "" : "err");
});
$("btnRing").addEventListener("click", async () => {
  const resp = await sendCmd(0x1a, new Uint8Array(0), 8000);
  log(isOk(resp) ? "響鈴指令成功，請聽裝置" : "響鈴無明確回應，請聽裝置是否有聲", isOk(resp) ? "" : "err");
});
$("btnRefresh").addEventListener("click", async () => {
  const resp = await sendCmd(0x13);
  log(isOk(resp) ? "刷新指令成功" : "刷新無明確回應", isOk(resp) ? "" : "err");
});
$("btnSeq").addEventListener("click", async () => {
  const resp = await sendCmd(0x1c, Uint8Array.of(0));
  log(isOk(resp) ? "已設為順序輪播" : "設定無明確回應", isOk(resp) ? "" : "err");
});
$("btnRandom").addEventListener("click", async () => {
  const resp = await sendCmd(0x1c, Uint8Array.of(1));
  log(isOk(resp) ? "已設為隨機輪播" : "設定無明確回應", isOk(resp) ? "" : "err");
});
async function slotAction(action, label) {
  const slot = Number($("slotSelect").value);
  const mode = Number($("modeSelect").value);
  const conf = new Uint8Array(12);
  conf.set([mode, action, slot, 0], 0);
  conf.set(u32be(Math.floor(Date.now() / 1000)), 4);
  conf.set(u32be(0), 8);
  const resp = await sendCmd(0x1b, conf, 10000);
  log(isOk(resp) ? `${label}成功（槽位 ${slot}）` : `${label}無明確回應`, isOk(resp) ? "" : "err");
}
$("btnShowSlot").addEventListener("click", () => slotAction(0, "顯示"));
$("btnDeleteSlot").addEventListener("click", async () => {
  if (!confirm(`確定刪除槽位 ${$("slotSelect").value} 的圖片？`)) return;
  await slotAction(3, "刪除");
});
let awakeTimer = null;
$("btnKeepAwake").addEventListener("click", async () => {
  if (awakeTimer) {
    clearInterval(awakeTimer); awakeTimer = null;
    $("btnKeepAwake").textContent = I18N[lang].fAwakeOff;
    log("維持喚醒已關");
    return;
  }
  const tick = async () => { try { await sendCmd(0x07, u32be(Math.floor(Date.now() / 1000)), 4000); } catch { /* logged inside */ } };
  await tick();
  awakeTimer = setInterval(tick, 45000);
  $("btnKeepAwake").textContent = I18N[lang].fAwakeOn;
  log("維持喚醒已開，每 45 秒時間同步一次");
});
$("btnRestart").addEventListener("click", async () => {
  if (!confirm("確定重新啟動裝置？")) return;
  const resp = await sendCmd(0x20, new Uint8Array(0), 4000);
  log(isOk(resp) ? "重新啟動指令成功" : "已送出重新啟動指令", "");
});

applyLang(lang);
if (!navigator.bluetooth) {
  log("此瀏覽器不支援 Web Bluetooth，請改用桌機或 Android 的 Chrome/Edge 開啟本頁。", "err");
} else {
  log("就緒。先按 SlideTag 背面按鈕喚醒，再按「連線到 SlideTag」。");
}

