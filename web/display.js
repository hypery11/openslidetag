import { W, H, REV, PALETTE, PATTERNS, packSixColor, buildXtekImage, convertCanvas, makeCanvas } from "./protocol.js";

const $ = id => document.getElementById(id);
const printNames = ["mtFuji", "luckyCat", "sail", "flower", "lemon", "valley"];
export const patterns = Object.keys(PATTERNS).map(key => ({ key, source: makeCanvas(PATTERNS[key]) }));
export const defaultCrop = () => ({ x: 0, y: 0, zoom: 1, turns: 0 });
export const reducedMotion = matchMedia("(prefers-reduced-motion: reduce)");

function canvas(size) {
  const c = document.createElement("canvas");
  c.width = c.height = size;
  return c;
}

async function decode(url) {
  const img = new Image();
  img.src = url;
  await img.decode();
  return img;
}

export async function samples() {
  const sheet = await decode(new URL("./prints.webp", import.meta.url));
  const w = sheet.naturalWidth / 3, h = sheet.naturalHeight / 2;
  return printNames.map((key, i) => ({
    key,
    source: makeCanvas((ctx, size) => {
      ctx.drawImage(sheet, i % 3 * w + 2, Math.floor(i / 3) * h + 2, w - 4, h - 4, 0, 0, size, size);
    }),
  }));
}

export async function importPhoto(file) {
  const url = URL.createObjectURL(file);
  try {
    const img = await decode(url);
    const original = document.createElement("canvas");
    const scale = Math.min(1, 1440 / Math.max(img.naturalWidth, img.naturalHeight));
    original.width = Math.max(1, Math.round(img.naturalWidth * scale));
    original.height = Math.max(1, Math.round(img.naturalHeight * scale));
    const ctx = original.getContext("2d");
    ctx.imageSmoothingQuality = "high";
    ctx.drawImage(img, 0, 0, original.width, original.height);
    const crop = defaultCrop();
    return { name: file.name, original, crop, source: cropped(original, crop) };
  } finally {
    URL.revokeObjectURL(url);
  }
}

// Crop offsets are fractions of a screen width in display coordinates.
export function cropped(original, crop, out = canvas(720)) {
  const s = out.width;
  const w = original.width, h = original.height;
  const factor = crop.zoom / Math.min(w, h);
  const maxX = Math.max(0, ((crop.turns % 2 ? h : w) * factor - 1) / 2);
  const maxY = Math.max(0, ((crop.turns % 2 ? w : h) * factor - 1) / 2);
  crop.x = Math.max(-maxX, Math.min(crop.x, maxX));
  crop.y = Math.max(-maxY, Math.min(crop.y, maxY));
  const ctx = out.getContext("2d");
  ctx.save();
  ctx.fillStyle = "white";
  ctx.fillRect(0, 0, s, s);
  ctx.translate((.5 + crop.x) * s, (.5 + crop.y) * s);
  ctx.rotate(-crop.turns * Math.PI / 2);
  ctx.scale(s * factor, s * factor);
  ctx.drawImage(original, -w / 2, -h / 2);
  ctx.restore();
  return out;
}

export function card(style, lines) {
  return makeCanvas((ctx, size) => {
    const block = (color, x, y, w, h) => {
      ctx.fillStyle = color;
      ctx.fillRect(x, y, w, h);
    };
    const label = (value, x, y, color, fontSize, weight) => {
      const family = 'Arial, "PingFang TC", "Microsoft JhengHei", sans-serif';
      const font = px => `${weight} ${px}px ${family}`;
      ctx.font = font(fontSize);
      const width = size - 2 * x;
      const length = ctx.measureText(value).width;
      if (length > width) ctx.font = font(Math.max(18, Math.floor(fontSize * width / length)));
      ctx.fillStyle = color;
      ctx.fillText(value, x, y, width);
    };
    const blue = "#1e3cb4", gold = "#f0c828", red = "#c81e1e";
    block("white", 0, 0, size, size);
    if (style === "ticket") {
      block(blue, 0, 0, size, 156);
      block(red, 0, 423, size, 57);
      for (let x = 28; x < 462; x += 26) block(blue, x, 341, 16, 3);
      label(lines[0], 32, 100, "white", 63, 700);
      lines.slice(1).forEach((line, i) => label(line, 32, [233, 299, 397][i], "black", [48, 36, 31][i], i ? 500 : 700));
    } else {
      if (style === "badge") {
        block(gold, 0, 0, size, 174);
        for (let i = 0; i < 4; i++) block([red, gold, "#28a050", blue][i], i * 120, 447, 120, 33);
      } else {
        block("black", 32, 37, 88, 12);
        block("black", 32, 174, 416, 4);
      }
      label(lines[0], 32, 124, "black", 66, 700);
      lines.slice(1).forEach((line, i) => label(line, 32, 250 + i * 72, "black", i ? 36 : 43, i ? 500 : 700));
    }
  });
}

export function frameFor(source, dither) {
  const indices = convertCanvas(source, dither);
  const file = buildXtekImage(packSixColor(indices));
  const bitmap = new ImageData(W, H);
  const data = bitmap.data;
  for (let i = 0; i < indices.length; i++) {
    const rgb = PALETTE[REV[indices[i]]];
    const off = i * 4;
    data[off] = rgb[0];
    data[off + 1] = rgb[1];
    data[off + 2] = rgb[2];
    data[off + 3] = 255;
  }
  return { file, bitmap };
}

export function thumbnail(source, size = 128) {
  const c = canvas(size);
  const ctx = c.getContext("2d");
  ctx.fillStyle = "white";
  ctx.fillRect(0, 0, size, size);
  ctx.imageSmoothingQuality = "high";
  ctx.drawImage(source, 0, 0, size, size);
  c.setAttribute("aria-hidden", "true");
  return c;
}

export function exportPNG(frame) {
  const out = canvas(W);
  out.getContext("2d").putImageData(frame.bitmap, 0, 0);
  const a = document.createElement("a");
  a.href = out.toDataURL("image/png");
  a.download = "OpenSlideTag-240.png";
  a.click();
}

// Draw the real converted bitmap immediately. The transition lives exclusively
// on a second bitmap so neither PNG export nor BLE can capture an intermediate.
let pendingPaint = 0;
let current;
const threshold = new Float32Array(W * H);
for (let i = 0; i < threshold.length; i++) {
  const x = i % W, y = Math.floor(i / W);
  threshold[i] = .67 * y / H + .13 * x / W + .2 * Math.random();
}

export function paint(frame, transition = "change") {
  const previous = current;
  current = frame;
  $("product").classList.remove("preparing");
  const ctx = $("previewCanvas").getContext("2d");
  const overlay = $("inkCanvas").getContext("2d");
  ctx.putImageData(frame.bitmap, 0, 0);
  $("compareRange").hidden = true;
  $("peekCanvas").getContext("2d").putImageData(frame.bitmap, 0, 0);
  ctx.canvas.parentElement.classList.remove("original");
  cancelAnimationFrame(pendingPaint);
  overlay.clearRect(0, 0, W, H);
  if (!previous || transition === "instant" || reducedMotion.matches) return;
  const refresh = transition === "refresh";
  const duration = refresh ? 1100 : 435;
  const layer = overlay.createImageData(W, H);
  const ink = new Uint32Array(layer.data.buffer);
  const base = new Uint32Array(previous.bitmap.data.buffer);
  const start = performance.now();
  function step(now) {
    const phase = (now - start) / duration;
    if (phase >= 1 || reducedMotion.matches) {
      overlay.clearRect(0, 0, W, H);
      return;
    }
    const position = phase * (refresh ? 1.35 : 1.08);
    for (let i = 0; i < ink.length; i++) {
      const dx = position - threshold[i];
      if (dx < 0) ink[i] = base[i];
      else if (refresh && dx < .13) ink[i] = 0xffe5e5e5 - (base[i] & 0x007f7f7f);
      else if (dx < (refresh ? .35 : .08)) ink[i] = 0xffebe9e4;
      else ink[i] = 0;
    }
    overlay.putImageData(layer, 0, 0);
    pendingPaint = requestAnimationFrame(step);
  }
  step(start);
}

export function showOriginal(source) {
  cancelAnimationFrame(pendingPaint);
  $("inkCanvas").getContext("2d").putImageData(current.bitmap, 0, 0);
  const ctx = $("previewCanvas").getContext("2d");
  ctx.fillStyle = "white";
  ctx.fillRect(0, 0, W, H);
  ctx.drawImage(source, 0, 0, W, H);
  ctx.canvas.parentElement.classList.add("original");
  const slider = $("compareRange");
  const position = () => slider.parentElement.style.setProperty("--split", slider.value + "%");
  slider.oninput = position;
  slider.value = 50;
  slider.hidden = false;
  position();
  slider.focus({ preventScroll: true });
}

export function syncCompactPreview() {
  const bounds = $("table").getBoundingClientRect();
  $("inspector").classList.toggle("compact-preview", bounds.bottom < bounds.height * .65);
}

export function mountModel(advance) {
  const model = $("product");
  for (let i = -6; i <= 6; i++) {
    const layer = document.createElement("i");
    layer.style.setProperty("--z", `${i * .071}em`);
    model.querySelector(".edge").append(layer);
  }
  const grain = canvas(160);
  const ctx = grain.getContext("2d");
  const noise = ctx.createImageData(160, 160);
  for (let i = 0; i < noise.data.length; i += 4) {
    noise.data[i] = noise.data[i + 1] = noise.data[i + 2] = Math.random() * 255;
    noise.data[i + 3] = 255;
  }
  ctx.putImageData(noise, 0, 0);
  model.style.setProperty("--grain", `url("${grain.toDataURL()}")`);

  const area = $("table");
  let raf = 0;
  let drag;
  function rest() {
    cancelAnimationFrame(raf);
    model.style.removeProperty("--rx");
    model.style.removeProperty("--ry");
    model.style.removeProperty("--shine");
  }
  area.addEventListener("pointermove", event => {
    if (event.pointerType !== "mouse" || reducedMotion.matches || drag || !$("compareRange").hidden) return;
    cancelAnimationFrame(raf);
    raf = requestAnimationFrame(() => {
      const bounds = area.getBoundingClientRect();
      const x = (event.clientX - bounds.left) / bounds.width - .5;
      const y = (event.clientY - bounds.top) / bounds.height - .5;
      model.style.setProperty("--rx", `${-14 * y}deg`);
      model.style.setProperty("--ry", `${17 * x}deg`);
      model.style.setProperty("--shine", `${x * 60}%`);
    });
  });
  area.addEventListener("pointerleave", rest);
  area.addEventListener("pointercancel", rest);
  reducedMotion.addEventListener("change", rest);

  // Capture horizontal drags on the tag only. The page keeps native vertical
  // scrolling and pinch zoom. Aborted gestures always return to the same slide.
  model.addEventListener("pointerdown", e => {
    if (!e.isPrimary || e.button !== 0 || e.target === $("compareRange") || !model.classList.contains("can-swipe")) return;
    rest();
    model.setPointerCapture(e.pointerId);
    drag = { id: e.pointerId, x: e.clientX, y: e.clientY };
  });
  model.addEventListener("pointermove", e => {
    if (drag?.id !== e.pointerId || reducedMotion.matches) return;
    const delta = Math.max(-1, Math.min(1, (e.clientX - drag.x) / 90));
    model.style.setProperty("--drag", delta);
  });
  function release(e) {
    if (e && e.pointerId !== drag?.id) return;
    drag = null;
    model.style.removeProperty("--drag");
  }
  model.addEventListener("pointerup", e => {
    if (drag?.id !== e.pointerId) return;
    const dx = e.clientX - drag.x, dy = e.clientY - drag.y;
    release(e);
    if (Math.abs(dx) > Math.max(36, Math.abs(dy) * 1.3)) advance(dx < 0 ? 1 : -1);
  });
  model.addEventListener("pointercancel", release);
  model.addEventListener("lostpointercapture", release);
  window.addEventListener("blur", () => release());

  // When the full model scrolls out of view on a phone, show the same
  // converted bitmap in the editor heading, without adding a floating panel.
  new ResizeObserver(syncCompactPreview).observe(area);
  window.addEventListener("scroll", syncCompactPreview, { passive: true });

  const ring = model.querySelector(".keyring");
  let swing, lift;
  return function move(direction = 0) {
    if (reducedMotion.matches) return;
    swing?.cancel();
    lift?.cancel();
    const angle = direction ? -direction * 4 : 8;
    swing = ring.animate([
      { rotate: "0deg" }, { rotate: angle + "deg", offset: .25 },
      { rotate: -angle * .36 + "deg", offset: .58 }, { rotate: "0deg" },
    ], { duration: 770, easing: "ease-out" });
    if (!direction) {
      lift = model.animate([
        { transform: "none" }, { transform: "translateY(-2%) rotate(1.8deg)", offset: .37 },
        { transform: "none" },
      ], { duration: 580, easing: "ease-out" });
    }
  };
}
