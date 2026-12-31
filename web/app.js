import { applyLanguage, t } from "./i18n.js";
import { insertIcons, setIcon } from "./icons.js";
import { u32be, PAGE_PAYLOAD } from "./protocol.js";
import { TagLink, TransferError, sleep, slotParams, success } from "./transport.js";
import { mountModel, paint, showOriginal, exportPNG, syncCompactPreview, reducedMotion } from "./display.js";
import { setupStarPrompt } from "./star-prompt.js";
import { createEditor } from "./editor.js";
import { $, all, notice, log, renderLog, confirmAction, positionNav, setupShell } from "./shell.js";

applyLanguage();
insertIcons();
const move = mountModel(advance);
const cueStar = setupStarPrompt(reducedMotion);

const slotCount = 12;
const modeKeys = { 1: "appMode", 2: "album", 3: "slides", 5: "countdown" };
const slot = () => Number($("slotSelect").value);
const link = new TagLink(log, () => disconnect(true));
const virtual = Array(slotCount).fill(null);
let slots = Array(slotCount).fill(null);
let connection = "offline", name = "", view = "studio", order = "";
let shownSlot = null;
let busy = false, pairing = false, pendingSync = false, awakeTimer = null;
let slideTimer = null, ringTimer, refreshTimer, progressInfo;
let flipped = false, comparing = false;
let session = 0;

const editor = createEditor({
  pause,
  update: transition => {
    if (!sliding) pause();
    faceFront();
    renderPreview(transition);
    controls();
    if (transition === "change" && !busy) cueStar();
  },
  notice,
  active: () => !busy && !pairing,
  switchToEditor: () => {
    if (view !== "studio") {
      history.pushState(null, "", "#studio");
      navigate();
    }
  },
  lock: setBusy,
});

for (let i = 0; i < slotCount; i++) {
  $("slotSelect").add(new Option("", String(i)));
  const b = document.createElement("button");
  b.dataset.slot = i;
  b.addEventListener("click", () => {
    $("slotSelect").value = i;
    updateSlots();
  });
  $("slotTiles").append(b);
}

function updateSlots() {
  const cur = slot();
  for (let i = 0; i < slotCount; i++) {
    const frame = slots[i];
    const title = t("slotNo", { slot: i });
    $("slotSelect").options[i].textContent = title;
    const b = $("slotTiles").children[i];
    const key = frame ? "slotFull" : connection === "virtual" ? "slotEmpty" : "slotNo";
    b.setAttribute("aria-label", t(key, { slot: i }));
    b.setAttribute("aria-pressed", i === cur);
    const number = document.createElement("span");
    number.textContent = i;
    b.replaceChildren();
    if (frame) {
      const c = document.createElement("canvas");
      c.width = c.height = 240;
      c.getContext("2d").putImageData(frame.bitmap, 0, 0);
      b.append(c);
    }
    b.append(number);
  }
  $("slotLabel").textContent = t("slotNo", { slot: cur });
}

function updateSettings() {
  const mode = Number($("modeSelect").value);
  $("intervalSelect").closest("label").hidden = mode !== 3;
  $("targetField").hidden = mode !== 5;
  $("targetInput").required = mode === 5;
  $("paceWarning").hidden = $("paceSelect").value !== "3";
  updateMeta();
}
$("slotSelect").onchange = updateSlots;
$("modeSelect").onchange = $("paceSelect").onchange = updateSettings;

function updateMeta() {
  const file = editor.frame?.file;
  if (!file || !editor.usable()) {
    $("previewInfo").textContent = t(file ? "previewFirst" : "loading");
    return;
  }
  const pages = Math.ceil(file.length / PAGE_PAYLOAD);
  const pace = Number($("paceSelect").value);
  const seconds = Math.max(2, Math.round(file.length / 9000 + (pace - 8) * pages * 5 / 1000));
  $("previewInfo").textContent = t("metadata", { size: (file.length / 1024).toFixed(1), pages, seconds });
}

function setBusy(value) {
  busy = value;
  if (busy) pause();
  controls();
}
function controls() {
  const connected = connection !== "offline";
  const sim = connection === "virtual";
  const disabled = busy || pairing;
  $("btnConnect").hidden = $("deviceCta").hidden = connected;
  $("btnConnect").disabled = disabled;
  $("btnDisconnect").hidden = !connected;
  $("btnDisconnect").disabled = busy;
  $("btnDisconnect").querySelector("span").textContent = t(sim ? "leaveSim" : "disconnect");
  $("commands").disabled = !connected || disabled;
  $("deviceConnect").disabled = $("simulate").disabled = disabled;
  $("editorFields").disabled = $("btnReset").disabled = disabled;
  for (const b of all("[data-source]")) b.disabled = disabled;
  $("btnUpload").disabled = $("btnBatch").disabled = disabled || !editor.frame || !editor.usable();
  $("btnUpload").querySelector("span").textContent = t(sim ? "sendVirtual" : "send");
  $("btnBatch").hidden = editor.photoCount <= 1;
  $("btnKeepAwake").setAttribute("aria-pressed", !!awakeTimer);
  $("btnSeq").setAttribute("aria-pressed", order === "sequential");
  $("btnRandom").setAttribute("aria-pressed", order === "shuffle");
  const status = pairing ? t("connecting") : sim ? t("simulated") : connected ? t("connected") + " · " + name : t("disconnected");
  $("connState").dataset.state = pairing ? "connecting" : connection;
  $("connState").querySelector("span").textContent = status;
  $("deviceName").textContent = connected && !sim ? name : status;
  $("deviceInfo").textContent = t(sim ? "virtualTip" : connected ? "deviceLinked" : "deviceTip");
  $("btnDownload").disabled = !visibleFrame();
  const hasMany = slideCount() > 1;
  $("product").classList.toggle("can-swipe", hasMany && !disabled);
  $("prevNext").hidden = !hasMany;
  $("btnPlay").hidden = document.querySelector(".play-divider").hidden = !!editor.frame && !hasMany;
  $("btnPlay").disabled = $("prev").disabled = $("next").disabled = disabled || !hasMany;
  $("btnCompare").disabled = !editor.canCompare;
  $("btnCompare").hidden = (!!editor.frame && !editor.canCompare) || isSlotView();
  $("btnRefreshPreview").disabled = !visibleFrame();
  playbackLabels();
  updateMeta();
}

function navigate() {
  pause();
  const previous = view;
  view = ["device", "activity"].includes(location.hash.slice(1)) ? location.hash.slice(1) : "studio";
  for (const panel of all(".view")) {
    panel.hidden = panel.id !== view;
    panel.classList.toggle("entered", !panel.hidden && previous !== view);
  }
  $("workspace").dataset.view = view;
  $(view).querySelector(".section-heading").prepend($("peek"));
  for (const a of all(".main-nav a")) {
    if (a.hash === "#" + view) a.setAttribute("aria-current", "page");
    else a.removeAttribute("aria-current");
  }
  positionNav();
  $("inspector").scrollTop = 0;
  window.scrollTo({ left: 0, top: 0, behavior: "instant" });
  if (view === "activity") renderLog();
  document.title = "OpenSlideTag · " + t(view === "studio" ? "title" : view);
  controls();
  if (view !== previous) renderPreview("change");
}

function translated() {
  editor.translate();
  updateSlots();
  updateSettings();
  controls();
  updateProgress();
  renderLog();
  document.title = "OpenSlideTag · " + t(view === "studio" ? "title" : view);
  $("connectionTip").textContent = t(linkHint());
  if ($("connectionError").dataset.message) $("connectionError").textContent = t($("connectionError").dataset.message);
  previewLabel();
}

// Preview motion never invokes the device. The slideshow advances only on
// explicit play and the preview layer never changes the bytes to be sent.
let sliding = false;
function isSlotView() { return view === "device" && shownSlot !== null && !!slots[shownSlot]; }
function visibleFrame() { return isSlotView() ? slots[shownSlot] : editor.frame; }
function slideCount() { return isSlotView() ? slots.filter(Boolean).length : editor.count(); }

function previewLabel() {
  const label = $("comparisonLabel");
  $("previewCanvas").setAttribute("aria-label", t(comparing ? "compare" : "preview"));
  label.hidden = flipped || (!comparing && !isSlotView());
  label.textContent = comparing ? t("original") : isSlotView() ? t(connection === "virtual" ? "simulatedSlot" : "slotNo", { slot: shownSlot }) : "";
}

function renderPreview(transition) {
  comparing = false;
  const frame = visibleFrame();
  if (frame) paint(frame, transition);
  previewLabel();
  playbackLabels();
}

function playbackLabels() {
  const playing = !!slideTimer;
  $("btnPlay").setAttribute("aria-pressed", playing);
  $("btnPlay").querySelector("span").textContent = t(playing ? "pause" : "play");
  const playIcon = playing ? "pause" : "play";
  if ($("btnPlay").querySelector("i").dataset.icon !== playIcon) setIcon($("btnPlay").querySelector("i"), playIcon);
  for (const [id, state, on, off] of [
    ["btnFlip", flipped, "front", "flip"],
    ["btnCompare", comparing, "seeInk", "compare"],
    ["btnExpand", document.body.classList.contains("expanded"), "collapse", "expand"],
  ]) {
    $(id).setAttribute("aria-pressed", state);
    $(id).setAttribute("aria-label", t(state ? on : off));
  }
}

function flip(value) {
  flipped = value;
  $("product").classList.toggle("flipped", value);
  playbackLabels();
  previewLabel();
}

function faceFront() { if (flipped) flip(false); }
function pause() {
  clearTimeout(slideTimer);
  slideTimer = null;
  $("btnPlay").classList.remove("playing");
  playbackLabels();
}

function advance(direction, autoplay = false) {
  if (busy || pairing || slideCount() < 2) return;
  if (!autoplay) pause();
  move(direction);
  faceFront();
  if (isSlotView()) {
    const available = slots.map((frame, i) => frame ? i : -1).filter(i => i >= 0);
    let step = direction;
    if (autoplay && order === "shuffle") step = 1 + Math.floor(Math.random() * (available.length - 1));
    shownSlot = available[(available.indexOf(shownSlot) + step + available.length) % available.length];
    if (!autoplay) {
      $("slotSelect").value = shownSlot;
      updateSlots();
    }
    renderPreview(autoplay ? "refresh" : "change");
    if (!autoplay) cueStar();
  } else {
    sliding = autoplay;
    editor.advance(direction, autoplay ? "refresh" : "change");
    sliding = false;
  }
}

function play() {
  if (slideTimer) return pause();
  if (slideCount() < 2) return;
  faceFront();
  if (comparing) renderPreview("instant");
  const delay = 3600;
  function schedule() {
    const b = $("btnPlay");
    b.style.setProperty("--time", delay + "ms");
    b.classList.remove("playing");
    void b.offsetWidth;
    b.classList.add("playing");
    slideTimer = setTimeout(() => {
      if (document.hidden || busy || slideCount() < 2) return pause();
      advance(1, true);
      schedule();
    }, delay);
    playbackLabels();
  }
  schedule();
}
$("prev").onclick = () => advance(-1);
$("next").onclick = () => advance(1);
$("btnPlay").onclick = play;
$("btnFlip").onclick = () => {
  pause();
  if (comparing) renderPreview("instant");
  flip(!flipped);
};
$("btnRefreshPreview").onclick = () => {
  pause();
  faceFront();
  renderPreview("refresh");
  const b = $("btnRefreshPreview");
  clearTimeout(refreshTimer);
  b.classList.add("inking");
  refreshTimer = setTimeout(() => b.classList.remove("inking"), 850);
};
$("btnDownload").onclick = () => {
  const frame = visibleFrame();
  if (frame) {
    exportPNG(frame);
    notice("savedPNG");
    cueStar();
  }
};
$("btnCompare").onclick = () => {
  pause();
  faceFront();
  if (comparing) return renderPreview("instant");
  comparing = true;
  showOriginal(editor.source);
  previewLabel();
  playbackLabels();
};
for (const b of all("[data-finish]")) b.onclick = () => {
  if (b.dataset.finish === $("product").dataset.shell) return;
  move();
  $("product").dataset.shell = b.dataset.finish;
  for (const option of all("[data-finish]")) option.setAttribute("aria-pressed", b === option);
};

let beforeExpand;
function expand(on, origin = $("btnExpand")) {
  if (on) beforeExpand = origin;
  document.body.classList.toggle("expanded", on);
  document.querySelector(".topbar").inert = $("inspector").inert = on;
  if (!on) syncCompactPreview();
  setIcon($("btnExpand").querySelector("i"), on ? "shrink" : "expand");
  playbackLabels();
  const target = !on && beforeExpand?.getClientRects().length ? beforeExpand : $("btnExpand");
  target.focus({ preventScroll: true });
}
$("peek").onclick = () => {
  faceFront();
  if (comparing) renderPreview("instant");
  expand(true, $("peek"));
};
$("btnExpand").onclick = () => expand(!document.body.classList.contains("expanded"));
document.addEventListener("keydown", e => {
  if (document.querySelector("dialog[open]") || !$("languages").hidden || e.ctrlKey || e.altKey || e.metaKey) return;
  if (e.key === "Escape" && comparing) {
    renderPreview("instant");
    return $("btnCompare").focus({ preventScroll: true });
  }
  if (e.key === "Escape" && document.body.classList.contains("expanded")) return expand(false);
  if (e.target.closest("input,select,textarea,[role=tab],[contenteditable]")) return;
  if (e.key === "ArrowLeft" || e.key === "ArrowRight") {
    e.preventDefault();
    advance(e.key === "ArrowLeft" ? -1 : 1);
  }
});
document.addEventListener("visibilitychange", () => { if (document.hidden) pause(); });

// Connection, including an explicitly local-only simulator. No path from
// the simulation writes to GATT or claims to read existing tag contents.
function linkHint() {
  return !window.isSecureContext ? "secure" : !navigator.bluetooth ? "unsupported" : "prepare";
}

function openConnect() {
  pause();
  const hint = linkHint();
  $("pair").hidden = hint !== "prepare";
  $("connectionTip").textContent = t(hint);
  $("connectionError").hidden = true;
  delete $("connectionError").dataset.message;
  $("connectDialog").showModal();
}
$("btnConnect").onclick = $("deviceConnect").onclick = openConnect;

function finishConnection(kind, label) {
  session++;
  name = label;
  connection = kind;
  slots = kind === "virtual" ? virtual : Array(slotCount).fill(null);
  shownSlot = null;
  $("connectDialog").close();
  updateSlots();
  controls();
  notice(kind === "virtual" ? "simulationStarted" : "connectedTag", { name });
}

function simulate() {
  pause();
  if (!busy && !pairing && connection === "offline") finishConnection("virtual", "");
}
$("tryVirtual").onclick = $("simulate").onclick = simulate;

$("connectDialog").oncancel = e => { if (pairing) e.preventDefault(); };
$("pair").onclick = async () => {
  if (busy || pairing || connection !== "offline") return;
  const dialog = $("connectDialog");
  const error = $("connectionError");
  pairing = true;
  dialog.classList.add("pairing");
  error.hidden = true;
  for (const b of dialog.querySelectorAll("button")) b.disabled = true;
  $("pair").querySelector("span").textContent = t("connecting");
  controls();
  try {
    const deviceName = await link.connect();
    finishConnection("real", deviceName);
  } catch (err) {
    const key = err.name === "NotFoundError" ? "cancelled"
      : ["SecurityError", "NotAllowedError"].includes(err.name) ? "noPermission" : "connectError";
    error.dataset.message = key;
    error.textContent = t(key);
    error.hidden = false;
    log(key, {}, key === "cancelled" ? "event" : "error");
  } finally {
    pairing = false;
    dialog.classList.remove("pairing");
    for (const b of dialog.querySelectorAll("button")) b.disabled = false;
    $("pair").querySelector("span").textContent = t("chooseDevice");
    controls();
  }
};

function disconnect(unexpected = false) {
  const wasSim = connection === "virtual";
  const url = new URL(location.href);
  if (wasSim && url.searchParams.get("demo") === "1") {
    url.searchParams.delete("demo");
    history.replaceState(history.state, "", url);
  }
  session++;
  pause();
  clearInterval(awakeTimer);
  clearTimeout(ringTimer);
  $("product").classList.remove("is-ringing");
  awakeTimer = null;
  link.disconnect();
  connection = "offline";
  shownSlot = null;
  slots = Array(slotCount).fill(null);
  name = order = "";
  $("confirmDialog").close();
  updateSlots();
  renderPreview("change");
  controls();
  if (unexpected) notice("linkLost", {}, "error");
  else notice(wasSim ? "simulationStopped" : "disconnected");
}
$("btnDisconnect").onclick = () => disconnect();
window.addEventListener("pagehide", () => {
  if (connection === "real") disconnect();
});

function ringMotion() {
  const model = $("product");
  clearTimeout(ringTimer);
  model.classList.remove("is-ringing");
  void model.offsetWidth;
  model.classList.add("is-ringing");
  ringTimer = setTimeout(() => model.classList.remove("is-ringing"), 2400);
}

const commands = {
  sync: () => [0x07, u32be(Math.floor(Date.now() / 1000))],
  ring: () => [0x1a, undefined, 8000],
  refresh: () => [0x13],
  sequential: () => [0x1c, Uint8Array.of(0)],
  shuffle: () => [0x1c, Uint8Array.of(1)],
  show: n => [0x1b, slotParams(Number($("modeSelect").value), 0, n), 10000],
  delete: n => [0x1b, slotParams(Number($("modeSelect").value), 3, n), 10000],
  restart: () => [0x20, undefined, 4000],
};

async function keepAwake() {
  if (awakeTimer) {
    clearInterval(awakeTimer);
    awakeTimer = null;
    return notice("awakeOff");
  }
  const id = session;
  if (connection === "real") {
    const response = await link.command(...commands.sync());
    if (!success(response)) return notice("commandUnclear", { action: "sync" }, "error");
  }
  if (id !== session) return;
  awakeTimer = setInterval(async () => {
    if (busy || pendingSync || connection !== "real" || id !== session) return;
    pendingSync = true;
    try {
      const ack = await link.command(...commands.sync());
      if (!success(ack)) log("commandUnclear", { action: "sync" }, "error");
    } catch {
      if (id === session) log("commandFailed", {}, "error");
    } finally {
      pendingSync = false;
    }
  }, 45000);
  notice("awakeOn");
}

async function runCommand(action) {
  if (busy || pendingSync) return notice("oneAtATime");
  if (connection === "offline") return openConnect();
  const id = session, n = slot(), sim = connection === "virtual";
  pause();
  if (sim && (action === "show" || action === "delete") && !slots[n]) {
    return notice("emptySlot", { slot: n }, "error");
  }
  if (action === "delete" || action === "restart") {
    const proceed = await confirmAction(t(action + "Confirm", { slot: n }), t(action + "Info"), action, true);
    if (!proceed || id !== session || busy) return;
  }
  if (pendingSync) return notice("oneAtATime");
  setBusy(true);
  try {
    if (action === "awake") return await keepAwake();
    if (!sim) {
      const ack = await link.command(...commands[action](n));
      if (!success(ack)) {
        if (action === "restart") return notice("restartSent");
        return notice("commandUnclear", { action }, "error");
      }
    } else {
      await sleep(170);
    }
    if (id !== session) return;
    if (action === "ring") ringMotion();
    if (action === "sequential" || action === "shuffle") order = action;
    if (action === "refresh") {
      faceFront();
      renderPreview("refresh");
    } else if (action === "show") {
      shownSlot = slots[n] ? n : null;
      faceFront();
      renderPreview("refresh");
    } else if (action === "delete") {
      slots[n] = null;
      if (shownSlot === n) {
        shownSlot = null;
        renderPreview("refresh");
      }
      updateSlots();
    } else if (action === "restart") {
      clearInterval(awakeTimer);
      awakeTimer = null;
      if (sim) {
        order = "";
        shownSlot = null;
        renderPreview("refresh");
      }
    }
    notice(sim ? "simulatedAction" : "confirmed", { action });
  } catch {
    if (id === session) notice("commandFailed", {}, "error");
  } finally {
    setBusy(false);
  }
}

for (const [id, action] of Object.entries({
  btnTimeSync: "sync", btnRing: "ring", btnRefresh: "refresh", btnSeq: "sequential",
  btnRandom: "shuffle", btnShowSlot: "show", btnDeleteSlot: "delete", btnKeepAwake: "awake", btnRestart: "restart",
})) $(id).onclick = () => runCommand(action);

function updateProgress() {
  $("progress").hidden = !progressInfo;
  if (!progressInfo) return;
  $("upProgress").value = progressInfo.pct;
  $("progressLabel").textContent = t(connection === "virtual" ? "simSending" : "sending", progressInfo);
}

function transferSettings() {
  const mode = Number($("modeSelect").value);
  const pace = Number($("paceSelect").value);
  const interval = mode === 3 ? Number($("intervalSelect").value) : 0;
  const target = mode === 5 ? Math.floor(new Date($("targetInput").value).getTime() / 1000) : 0;
  if (mode === 5 && (!target || target <= Date.now() / 1000 || target > 0xffffffff)) {
    $("targetInput").focus();
    notice("invalidTarget", {}, "error");
    return null;
  }
  return { mode, pace, interval, target };
}

async function send(batch) {
  if (busy || pendingSync) return notice("oneAtATime");
  if (!editor.frame || !editor.usable()) return notice("previewFirst", {}, "error");
  pause();
  const count = batch ? editor.photoCount : 1;
  const start = slot(), end = start + count - 1;
  if (!count || end >= slotCount) {
    $("slotSelect").focus();
    return notice("noRoom", { room: slotCount - start, slot: start }, "error");
  }
  const settings = transferSettings();
  if (!settings) return;
  if (connection === "offline") return openConnect();

  const id = session, sim = connection === "virtual";
  if (!sim || slots.slice(start, end + 1).some(Boolean)) {
    const title = t(batch ? "confirmBatch" : "confirmSend", { slot: start, end });
    const proceed = await confirmAction(title, t("overwrite", { count }), sim ? "sendVirtual" : "send");
    if (!proceed || id !== session || busy) return;
  }
  if (pendingSync) return notice("oneAtATime");
  let done = 0;
  setBusy(true);
  faceFront();
  if (comparing) renderPreview("instant");
  try {
    for (let n = 0; n < count; n++) {
      if (session !== id) throw new TransferError("linkLost");
      const dest = start + n;
      if (batch) {
        $("slotSelect").value = dest;
        updateSlots();
        editor.selectPhoto(n);
      }
      const frame = editor.frame;
      const progress = pct => {
        progressInfo = { pct, slot: dest, n: n + 1, count };
        updateProgress();
      };
      progress(0);
      if (sim) {
        for (let i = 1; i <= 10; i++) {
          await sleep(65);
          progress(i * 10);
        }
      } else {
        const bytes = frame.file.length;
        log("startTransfer", { slot: dest, mode: modeKeys[settings.mode], bytes, pages: Math.ceil(bytes / PAGE_PAYLOAD) });
        await link.upload(frame.file, dest, settings, progress);
      }
      if (id !== session) throw new TransferError("linkLost");
      slots[dest] = frame;
      shownSlot = dest;
      done++;
      updateSlots();
      if (isSlotView()) renderPreview("change");
      if (batch) log(sim ? "sentVirtual" : "sent", { slot: dest });
      if (!sim && n < count - 1) await sleep(1000);
    }
    if (sim) renderPreview("refresh");
    if (batch) notice(sim ? "simBatch" : "sentBatch", { count });
    else notice(sim ? "sentVirtual" : "sent", { slot: start });
  } catch (err) {
    if (session === id) notice(err instanceof TransferError ? err.message : "transferFailed", {}, "error");
    if (batch) log("failedBatch", { done, count }, "error");
  } finally {
    progressInfo = null;
    updateProgress();
    setBusy(false);
    if (done === count) cueStar();
  }
}
$("btnUpload").onclick = () => send(false);
$("btnBatch").onclick = () => send(true);
$("btnReset").onclick = async () => {
  pause();
  if (!await confirmAction(t("reset"), t("resetText"), "reset")) return;
  $("slotSelect").value = "0";
  $("modeSelect").value = "2";
  $("paceSelect").value = "8";
  $("targetInput").value = "";
  $("intervalSelect").value = "0";
  editor.reset();
  updateSettings();
  updateSlots();
  notice("resetDone");
};

setupShell({
  navigate,
  onLanguage: translated,
  onHelp: () => { pause(); $("helpDialog").showModal(); },
});
updateSettings();
updateSlots();
navigate();
log("ready");
editor.init();
// A shared demo opens the local simulator only. Pairing still needs a user gesture.
if (new URLSearchParams(location.search).get("demo") === "1") simulate();
document.body.classList.remove("booting");
