import { t, applyLanguage, preference } from "./i18n.js";
import { setIcon } from "./icons.js";

export const $ = id => document.getElementById(id);
export const all = selector => [...document.querySelectorAll(selector)];

const events = [];
let filter = "all", lastNotice, toastTimer;

function message({ key, values }) {
  return t(key, {
    ...values,
    action: values.action ? t(values.action) : "",
    mode: values.mode ? t(values.mode) : "",
  });
}

export function renderLog() {
  const time = new Intl.DateTimeFormat(document.documentElement.lang, {
    hour: "2-digit", minute: "2-digit", second: "2-digit", hourCycle: "h23",
  });
  const rows = [];
  for (const record of events) {
    const wire = record.type === "tx" || record.type === "rx";
    if (filter === "wire" && !wire || filter === "error" && record.type !== "error") continue;
    const row = document.createElement("li");
    row.className = record.type;
    const clock = document.createElement("time");
    clock.dateTime = record.date.toISOString();
    clock.textContent = time.format(record.date);
    const text = document.createElement("span");
    text.textContent = wire ? record.type.toUpperCase() + "  " + record.values.raw : message(record);
    row.append(clock, text);
    rows.push(row);
  }
  $("log").replaceChildren(...rows);
  $("emptyLog").hidden = rows.length !== 0;
  $("btnClear").disabled = !events.length;
}

export function log(key, values = {}, type = "event") {
  events.unshift({ date: new Date(), key, values, type });
  if (events.length > 200) events.length = 200;
  if (!$("activity").hidden) renderLog();
}

export function notice(key, values = {}, type = "event") {
  log(key, values, type);
  lastNotice = { key, values };
  const toast = $("toast");
  clearTimeout(toastTimer);
  toast.classList.toggle("error", type === "error");
  setIcon(toast.querySelector("i"), type === "error" ? "alert" : "check");
  toast.querySelector("span").textContent = message(lastNotice);
  toast.hidden = false;
  toastTimer = setTimeout(() => { toast.hidden = true; lastNotice = null; }, type === "error" ? 5200 : 3000);
}

export function confirmAction(title, text, key, destructive = false) {
  const dialog = $("confirmDialog");
  $("confirmTitle").textContent = title;
  $("confirmText").textContent = text;
  $("confirmAction").textContent = t(key);
  $("confirmAction").classList.toggle("destructive", destructive);
  dialog.returnValue = "";
  return new Promise(resolve => {
    dialog.addEventListener("close", () => resolve(dialog.returnValue === "ok"), { once: true });
    dialog.showModal();
  });
}

export function positionNav() {
  const nav = document.querySelector(".main-nav");
  const selected = nav.querySelector("[aria-current]");
  const marker = nav.querySelector(".nav-marker");
  marker.style.width = selected.offsetWidth + "px";
  marker.style.transform = `translateX(${selected.offsetLeft}px)`;
}

function tips() {
  let timer;
  const tip = $("tooltip");
  function hide() {
    clearTimeout(timer);
    tip.hidden = true;
  }
  function show(target, immediate) {
    hide();
    if (!target || target.matches(":disabled") || target.closest("dialog")) return;
    timer = setTimeout(() => {
      if (!target.getClientRects().length) return;
      const rect = target.getBoundingClientRect();
      tip.dataset.tip = target.dataset.tip || "";
      tip.textContent = tip.dataset.tip ? t(tip.dataset.tip) : target.getAttribute("aria-label");
      tip.hidden = false;
      let left = rect.left + (rect.width - tip.offsetWidth) / 2;
      left = Math.max(7, Math.min(innerWidth - tip.offsetWidth - 7, left));
      const y = rect.top > tip.offsetHeight + 14 ? rect.top - tip.offsetHeight - 8 : rect.bottom + 8;
      tip.style.setProperty("--x", left + "px");
      tip.style.setProperty("--y", y + "px");
    }, immediate ? 0 : 450);
  }
  document.addEventListener("pointerover", e => {
    if (e.pointerType === "mouse") show(e.target.closest("[data-label]"));
  });
  document.addEventListener("pointerout", hide);
  document.addEventListener("pointerdown", hide);
  document.addEventListener("focusin", e => {
    if (e.target.matches(":focus-visible[data-label]")) show(e.target, false);
  });
  document.addEventListener("focusout", hide);
  document.addEventListener("scroll", hide, true);
  document.addEventListener("keydown", hide);
  for (const b of all("[data-hint]")) b.onclick = () => show(b, true);
}

// Offer one quiet invitation. Once the visitor notices the link, leave it alone.
function inviteStar() {
  const link = document.querySelector(".topbar .repo-star");
  const motion = matchMedia("(prefers-reduced-motion: no-preference)");
  if (!motion.matches) return;

  const listeners = new AbortController();
  const options = { signal: listeners.signal, passive: true };
  let timer;
  function finish() {
    clearTimeout(timer);
    listeners.abort();
    link.classList.remove("inviting");
  }
  function invite() {
    const rect = link.getBoundingClientRect();
    if (document.hidden || !motion.matches || rect.top < 0 || rect.bottom > innerHeight ||
        $("studio").hidden || $("editorFields").disabled || !$("languages").hidden || lastNotice ||
        document.querySelector("dialog[open], .expanded, .preparing, .dragover, .playing, #compareRange:not([hidden])") ||
        document.activeElement?.matches("input, textarea, select, [contenteditable]")) return finish();
    link.addEventListener("animationend", finish, options);
    link.addEventListener("animationcancel", finish, options);
    link.classList.add("inviting");
  }
  function waitForPause() {
    if (link.classList.contains("inviting")) return finish();
    clearTimeout(timer);
    if (!document.hidden) timer = setTimeout(invite, 4500 + Math.random() * 3500);
  }
  for (const type of ["pointerdown", "keydown", "scroll", "visibilitychange"]) {
    document.addEventListener(type, waitForPause, { ...options, capture: true });
  }
  for (const type of ["pointerenter", "focus", "click"]) link.addEventListener(type, finish, options);
  waitForPause();
}

export function setupShell({ onLanguage, onHelp, navigate }) {
  tips();
  inviteStar();
  const button = $("btnLang"), menu = $("languages");
  function setOpen(open) {
    menu.hidden = !open;
    button.setAttribute("aria-expanded", open);
  }
  function change(choice) {
    applyLanguage(choice);
    if (lastNotice) $("toast").querySelector("span").textContent = message(lastNotice);
    onLanguage();
    positionNav();
  }
  button.onclick = () => {
    setOpen(menu.hidden);
    if (!menu.hidden) menu.querySelector("[aria-pressed=true]").focus({ preventScroll: true });
  };
  for (const entry of menu.children) {
    entry.onclick = () => { setOpen(false); change(entry.dataset.locale); button.focus({ preventScroll: true }); };
  }
  button.parentElement.onkeydown = e => {
    if (e.key === "Escape" && !menu.hidden) {
      e.stopPropagation();
      setOpen(false);
      button.focus();
    }
    if (e.key === "ArrowDown" || e.key === "ArrowUp") {
      e.preventDefault();
      const entries = [...menu.children];
      if (menu.hidden) setOpen(true);
      const selected = entries.indexOf(document.activeElement);
      const step = e.key === "ArrowUp" ? -1 : 1;
      const target = selected < 0 ? (step === 1 ? 0 : entries.length - 1) : (selected + step + entries.length) % entries.length;
      entries[target].focus();
    }
  };
  const outside = e => { if (!e.target.closest(".language")) setOpen(false); };
  document.addEventListener("pointerdown", outside);
  document.addEventListener("focusin", outside);
  window.addEventListener("languagechange", () => { if (preference === "auto") change("auto"); });
  for (const a of all('.topbar a[href^="#"]')) {
    a.onclick = e => {
      if (e.ctrlKey || e.metaKey || e.shiftKey || e.altKey) return;
      e.preventDefault();
      if (a.hash !== location.hash) history.pushState(null, "", a.hash);
      navigate();
    };
  }
  window.addEventListener("hashchange", navigate);
  new ResizeObserver(positionNav).observe(document.querySelector(".main-nav"));
  for (const b of all("[data-dismiss]")) b.onclick = () => b.closest("dialog").close();
  for (const dialog of all("dialog")) {
    dialog.addEventListener("click", e => {
      if (e.target !== dialog) return;
      const r = dialog.getBoundingClientRect();
      if (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom) {
        if (!dialog.classList.contains("pairing")) dialog.close();
      }
    });
  }
  $("help").onclick = $("deviceHelp").onclick = onHelp;
  $("btnClear").onclick = () => { events.length = 0; renderLog(); };
  all("[data-filter]").forEach((item, n) => {
    item.onclick = () => {
      filter = item.dataset.filter;
      item.parentElement.style.setProperty("--segment", n);
      for (const b of all("[data-filter]")) b.setAttribute("aria-pressed", b === item);
      renderLog();
    };
  });
}
