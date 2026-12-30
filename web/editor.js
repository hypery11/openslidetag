import { t } from "./i18n.js";
import { samples, patterns, importPhoto, frameFor, card, thumbnail, cropped, defaultCrop, reducedMotion } from "./display.js";
import { $, all, confirmAction } from "./shell.js";

const lines = ["cardTitle", "cardLine1", "cardLine2", "cardLine3"].map($);
const tabs = all("[data-source]");

export function createEditor({ update, notice, active, switchToEditor, lock, pause }) {
  let prints = [];
  let photos = [];
  let viewingPhotos = false;
  let otherIndex = 0;
  let kind = "image";
  let index = 0, patternIndex = 0;
  let style = "badge";
  let customText = false;
  let printDither = false, photoDither = true;
  let frame, source, loading = false;

  const items = () => viewingPhotos ? photos : prints;
  const usable = () => kind !== "text" || lines.some(input => input.value.trim());
  const count = () => kind === "pattern" ? patterns.length : kind === "image" ? items().length : 1;

  function render(transition = "change") {
    if (kind === "image") {
      source = items()[index]?.source;
      $("ditherCheck").checked = viewingPhotos ? photoDither : printDither;
      $("moveEarlier").disabled = index === 0;
      $("moveLater").disabled = index >= photos.length - 1;
      $("position").textContent = source
        ? [index + 1, items().length].map(n => String(n).padStart(2, "0")).join(" / ") : "";
      for (const [n, button] of [...$("film").children].entries()) {
        button.setAttribute("aria-pressed", n === index);
      }
    } else if (kind === "pattern") {
      source = patterns[patternIndex].source;
      all("[data-pattern]").forEach((b, n) => b.setAttribute("aria-pressed", n === patternIndex));
    } else {
      source = card(style, lines.map(input => input.value.trim()));
      all("[data-card]").forEach(b => b.setAttribute("aria-pressed", b.dataset.card === style));
    }
    frame = source ? frameFor(source, kind === "image" && $("ditherCheck").checked) : null;
    update(transition);
  }

  function advance(step, transition = "change") {
    const n = count();
    if (n <= 1) return;
    if (kind === "image") index = (index + step + n) % n;
    if (kind === "pattern") patternIndex = (patternIndex + step + n) % n;
    render(transition);
  }

  function filmLabels() {
    const custom = viewingPhotos;
    $("dropZone").classList.toggle("compact", custom);
    const browse = document.querySelector(".drop-title b");
    browse.textContent = t(custom ? "replace" : "browse");
    $("fileActions").hidden = !photos.length;
    $("showSamples").querySelector("span").textContent = t(custom ? "samples" : "photos");
    $("btnPreview").hidden = !custom;
    document.querySelector(".queue-tools").hidden = !custom;
    $("moveEarlier").hidden = $("moveLater").hidden = photos.length < 2;
    const heading = document.querySelector(".film-title h2");
    heading.textContent = t(custom ? "photos" : "samples");
    $("film").setAttribute("aria-label", heading.textContent);
    for (const [n, b] of [...$("film").children].entries()) {
      const item = items()[n];
      const label = item.key ? t(item.key) : item.name || t("paste");
      b.setAttribute("aria-label", label);
      b.title = label;
    }
    $("fileInfo").textContent = t(loading ? "loading" : "formats");
    $("dropZone").setAttribute("aria-busy", loading);
    $("film").setAttribute("aria-busy", loading || !items().length);
  }

  let dragging = null;

  function reorder(from, to) {
    if (!active() || !viewingPhotos || from == null || from === to || !photos[to]) return;
    const oldRects = new Map(photos.map((item, n) => [item, $("film").children[n].getBoundingClientRect()]));
    photos.splice(to, 0, ...photos.splice(from, 1));
    index = to;
    buildFilm();
    render("instant");
    if (!reducedMotion.matches) {
      photos.forEach((photo, n) => {
        const b = $("film").children[n], before = oldRects.get(photo), after = b.getBoundingClientRect();
        if (before.left === after.left && before.top === after.top) return;
        b.animate([
          { transform: `translate(${before.left - after.left}px,${before.top - after.top}px)` },
          { transform: "none" },
        ], { duration: 300, easing: "cubic-bezier(.22,.75,.22,1)" });
      });
    }
    notice("reordered", { n: to + 1 });
  }

  function buildFilm() {
    dragging = null;
    $("film").replaceChildren(...items().map((item, n) => {
      const b = document.createElement("button");
      b.type = "button";
      b.append(thumbnail(item.source));
      b.onclick = () => { index = n; render(); };
      if (viewingPhotos && photos.length > 1) {
        b.draggable = true;
        b.ondragstart = e => {
          dragging = n;
          e.dataTransfer.effectAllowed = "move";
          e.dataTransfer.setData("application/x-ost-photo", String(n));
        };
        b.ondragover = e => {
          if (dragging === null) return;
          e.preventDefault();
          e.dataTransfer.dropEffect = "move";
          if (n !== dragging) b.classList.add("receiving");
        };
        b.ondragleave = () => b.classList.remove("receiving");
        b.ondrop = e => {
          if (dragging === null) return;
          e.preventDefault();
          b.classList.remove("receiving");
          reorder(dragging, n);
        };
        b.ondragend = () => {
          dragging = null;
          for (const el of all(".film .receiving")) el.classList.remove("receiving");
        };
      }
      return b;
    }));
    filmLabels();
  }

  function select(next, transition) {
    kind = next;
    for (const [n, tab] of tabs.entries()) {
      const on = tab.dataset.source === kind;
      $(tab.getAttribute("aria-controls")).hidden = !on;
      tab.setAttribute("aria-selected", on);
      tab.tabIndex = on ? 0 : -1;
      if (on) tab.parentElement.style.setProperty("--segment", n);
    }
    render(transition);
  }

  tabs.forEach((tab, n) => {
    tab.onclick = () => select(tab.dataset.source);
    tab.onkeydown = event => {
      const dest = { ArrowRight: n + 1, ArrowLeft: n - 1, Home: 0, End: tabs.length - 1 }[event.key];
      if (dest === undefined) return;
      event.preventDefault();
      const target = tabs[(dest + tabs.length) % tabs.length];
      target.focus();
      target.click();
    };
  });

  $("ditherCheck").onchange = event => {
    if (viewingPhotos) photoDither = event.target.checked;
    else printDither = event.target.checked;
    render();
  };
  $("showSamples").onclick = () => {
    viewingPhotos = !viewingPhotos;
    [index, otherIndex] = [otherIndex, index];
    buildFilm();
    render();
    $("film").children[index]?.focus({ preventScroll: true });
  };
  $("moveEarlier").onclick = () => reorder(index, index - 1);
  $("moveLater").onclick = () => reorder(index, index + 1);
  $("removePhoto").onclick = async () => {
    pause();
    const selected = photos[index];
    if (!selected || !viewingPhotos) return;
    if (!await confirmAction(t("removeConfirm", { n: index + 1 }), t("removeInfo"), "removePhoto", true)) return;
    if (!active() || !viewingPhotos || photos[index] !== selected) return;
    photos.splice(index, 1);
    viewingPhotos = photos.length > 0;
    index = viewingPhotos ? Math.min(index, photos.length - 1) : otherIndex;
    buildFilm();
    render();
    $("film").children[index]?.focus({ preventScroll: true });
  };
  lines.forEach(input => input.oninput = () => {
    customText = true;
    render("instant");
  });
  all("[data-card]").forEach(b => b.onclick = () => {
    style = b.dataset.card;
    render();
  });
  all("[data-pattern]").forEach((b, n) => {
    const dest = b.querySelector("canvas");
    dest.getContext("2d").drawImage(patterns[n].source, 0, 0, dest.width, dest.height);
    b.onclick = () => { patternIndex = n; render(); };
  });

  function translate() {
    filmLabels();
    if (!customText) lines.forEach((input, n) => input.value = t("cardExample" + n));
    if (!customText && kind === "text") render("instant");
  }

  function reset() {
    index = patternIndex = otherIndex = 0;
    viewingPhotos = false;
    photos = [];
    customText = printDither = false;
    photoDither = true;
    style = "badge";
    buildFilm();
    translate();
    select("image");
  }

  async function load(files) {
    if (!files.length || !active()) return;
    if (files.length > 12) return notice("tooMany", {}, "error");
    if (files.some(f => !f || (f.type && !f.type.startsWith("image/")))) {
      return notice("imageError", {}, "error");
    }
    loading = true;
    lock(true);
    filmLabels();
    try {
      // Decode sequentially to bound peak memory on mobile. Only replace the
      // previous draft if the entire selection can be used.
      const batch = [];
      for (const file of files) batch.push(await importPhoto(file));
      if (!viewingPhotos) otherIndex = index;
      viewingPhotos = true;
      photos = batch;
      index = 0;
      switchToEditor();
      buildFilm();
      select("image");
      notice("imported", { count: batch.length });
    } catch {
      notice("imageError", {}, "error");
    } finally {
      loading = false;
      lock(false);
      filmLabels();
    }
  }

  $("dropZone").onclick = () => $("fileInput").click();
  $("fileInput").onchange = e => {
    const incoming = [...e.target.files];
    e.target.value = "";
    load(incoming);
  };
  const veil = document.querySelector(".drop-overlay");
  function dragEnd() {
    veil.hidden = true;
    $("dropZone").classList.remove("dragover");
  }
  document.addEventListener("dragover", e => {
    if (!e.dataTransfer?.types.includes("Files")) return;
    e.preventDefault();
    if (!active() || document.querySelector("dialog[open]")) return;
    veil.hidden = false;
    $("dropZone").classList.add("dragover");
  });
  document.addEventListener("dragleave", e => { if (!e.relatedTarget) dragEnd(); });
  document.addEventListener("dragend", dragEnd);
  document.addEventListener("drop", e => {
    dragEnd();
    if (!e.dataTransfer?.files.length) return;
    e.preventDefault();
    if (!document.querySelector("dialog[open]")) load([...e.dataTransfer.files]);
  });
  document.addEventListener("paste", e => {
    if (document.querySelector("dialog[open]")) return;
    const images = [...(e.clipboardData?.files || [])].filter(f => f.type.startsWith("image/"));
    if (images.length) { e.preventDefault(); load(images); }
  });

  initCrop(() => {
    pause();
    return photos[index];
  }, () => {
    buildFilm();
    render();
  });

  async function init() {
    translate();
    try {
      prints = await samples();
    } catch {
      prints = patterns;
      notice("sampleError", {}, "error");
    }
    if (!viewingPhotos) {
      buildFilm();
      if (kind === "image") render("instant");
    }
  }

  return {
    init, translate, reset, count, advance, usable,
    get frame() { return frame; },
    get source() { return source; },
    get canCompare() { return !!source && kind === "image"; },
    get photoCount() { return kind === "image" && viewingPhotos ? photos.length : 0; },
    selectPhoto(n) { index = n; render(); },
  };
}

function initCrop(getPhoto, onApply) {
  const dialog = $("cropDialog"), canvas = $("cropCanvas"), zoom = $("zoom");
  let photo, crop, drag;

  function redraw() { cropped(photo.original, crop, canvas); }

  $("btnPreview").onclick = () => {
    photo = getPhoto();
    if (!photo) return;
    crop = { ...photo.crop };
    zoom.value = crop.zoom;
    redraw();
    dialog.showModal();
  };
  zoom.oninput = () => {
    const ratio = Number(zoom.value) / crop.zoom;
    crop.x *= ratio;
    crop.y *= ratio;
    crop.zoom = Number(zoom.value);
    redraw();
  };
  $("rotate").onclick = () => {
    crop.turns = (crop.turns + 1) % 4;
    [crop.x, crop.y] = [crop.y, -crop.x];
    redraw();
  };
  $("cropReset").onclick = () => {
    crop = defaultCrop();
    zoom.value = 1;
    redraw();
  };
  $("cropApply").onclick = () => {
    photo.crop = crop;
    photo.source = cropped(photo.original, crop);
    dialog.close();
    onApply();
  };

  function release() {
    const id = drag?.id;
    drag = null;
    if (id != null && canvas.hasPointerCapture(id)) canvas.releasePointerCapture(id);
  }
  canvas.onpointerdown = e => {
    if (e.button !== 0 || !e.isPrimary || drag) return;
    canvas.setPointerCapture(e.pointerId);
    drag = { id: e.pointerId, x: e.clientX, y: e.clientY };
  };
  canvas.onpointermove = e => {
    if (!drag || drag.id !== e.pointerId) return;
    crop.x += (e.clientX - drag.x) / canvas.clientWidth;
    crop.y += (e.clientY - drag.y) / canvas.clientHeight;
    drag.x = e.clientX;
    drag.y = e.clientY;
    redraw();
  };
  for (const event of ["pointerup", "pointercancel", "lostpointercapture"]) {
    canvas.addEventListener(event, e => { if (drag?.id === e.pointerId) release(); });
  }
  window.addEventListener("blur", release);
  dialog.onclose = () => { release(); photo = crop = null; };
  canvas.onkeydown = e => {
    const delta = { ArrowUp: [0,-1], ArrowDown: [0,1], ArrowLeft: [-1,0], ArrowRight: [1,0] }[e.key];
    if (!delta) return;
    e.preventDefault();
    const step = e.shiftKey ? .1 : .02;
    crop.x += delta[0] * step;
    crop.y += delta[1] * step;
    redraw();
  };
}
