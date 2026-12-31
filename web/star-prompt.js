// The link works without this enhancement. Only the star moves.
export function setupStarPrompt(reducedMotion) {
  const link = document.querySelector(".topbar .repo-star");
  if (!link) return () => {};

  const listeners = new AbortController();
  const options = { signal: listeners.signal };
  let pending, reminder, observer;
  let nextAllowed = 0;

  function stop() {
    clearTimeout(pending);
    pending = null;
    link.classList.remove("inviting");
  }

  function play() {
    pending = null;
    if (document.hidden || reducedMotion.matches || link.matches(":hover, :focus-visible")) return;
    if (document.querySelector("dialog[open], .expanded, .dragover, .playing, #editorFields:disabled, " +
        "#languages:not([hidden]), #compareRange:not([hidden]), #toast.error:not([hidden])")) return;
    if (document.activeElement?.matches("input:not([type=checkbox]), textarea, select, [contenteditable]")) return;
    const rect = link.getBoundingClientRect();
    if (!rect.height || rect.top < 0 || rect.bottom > innerHeight) return;
    link.classList.add("inviting");
    nextAllowed = performance.now() + 3200;
  }

  // Coalesce rapid edits into a single cue. Further input never resets the clock.
  function cue(delay = 0) {
    if (listeners.signal.aborted || reducedMotion.matches || document.hidden || pending != null) return;
    pending = setTimeout(play, Math.max(delay, nextAllowed - performance.now()));
  }

  function dismiss() {
    stop();
    clearTimeout(reminder);
    observer?.disconnect();
    listeners.abort();
  }
  link.addEventListener("click", dismiss, options);
  link.addEventListener("auxclick", dismiss, options);
  for (const type of ["animationend", "animationcancel"]) {
    link.addEventListener(type, event => {
      if (event.animationName === "star-hop") link.classList.remove("inviting");
    }, options);
  }
  document.addEventListener("visibilitychange", () => document.hidden ? stop() : cue(300), options);
  document.addEventListener("close", () => cue(350), { ...options, capture: true });
  reducedMotion.addEventListener("change", () => reducedMotion.matches ? stop() : cue(300), options);
  if ("IntersectionObserver" in window) {
    observer = new IntersectionObserver(([entry]) => {
      if (entry.intersectionRatio >= .98) cue(400);
      else stop();
    }, { threshold: .98 });
    observer.observe(link);
  }

  cue(500);
  // Two follow-ups on a fresh page, independent of clicks, keystrokes and scrolls.
  function remind(remaining) {
    if (!remaining) return;
    reminder = setTimeout(() => {
      cue();
      remind(remaining - 1);
    }, 9000 + Math.random() * 5000);
  }
  remind(2);
  return cue;
}
