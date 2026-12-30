// OpenSlideTag web console — Web Bluetooth control for XT-protocol e-ink tags.
// Protocol ported from tools/xte_protocol.py (clean-room interop with your own device).

const XT_SERVICE = "00002760-08c2-11e1-9073-0e8ac72e1001";
const XT_WRITE = "00002760-08c2-11e1-9073-0e8ac72e0001";
const XT_NOTIFY = "00002760-08c2-11e1-9073-0e8ac72e0002";
const W = 240, H = 240;
const PALETTE = [[0,0,0],[255,255,255],[240,200,40],[200,30,30],[30,60,180],[40,160,80]];
const XT_INDEX = [0, 1, 2, 3, 5, 6]; // palette position -> device nibble
const PAGE_PAYLOAD = 1211;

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
  // Transparent pixels represent unprinted paper, including on imported PNGs.
  ctx.fillStyle = "#fff";
  ctx.fillRect(0, 0, W, H);
  ctx.imageSmoothingQuality = "high";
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
        for (const [dx, dy, wgt] of DIFFUSION) {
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
const DIFFUSION = [[1,0,7/16],[-1,1,3/16],[0,1,5/16],[1,1,1/16]];
const REV = { 0:0, 1:1, 2:2, 3:3, 5:4, 6:5 }; // XT nibble -> palette position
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

export { XT_SERVICE, XT_WRITE, XT_NOTIFY, W, H, PALETTE, REV, PAGE_PAYLOAD,
  u32be, commandFrame, pageFrames, packSixColor, buildXtekImage, convertCanvas, makeCanvas, PATTERNS };
