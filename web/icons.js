// Shared 24-unit line icons. The only paths inserted into the DOM live here.
const glyphs = {
  resize: '<path d="m8 7-5 5 5 5m8-10 5 5-5 5"/>',
  image: '<rect x="3" y="3" width="18" height="18" rx="4"/><circle cx="8.5" cy="8.5" r="1.6"/><path d="m4 18 5-5 3.5 3.5 3.8-5a1 1 0 0 1 1.5-.1L21 15"/>',
  studio: '<path d="m3 17 1-3L15.7 2.8a2.2 2.2 0 0 1 3.1 0l1.6 1.6a2.2 2.2 0 0 1 0 3.1L9 19l-6 1.7ZM13.8 5l4.9 4.6M14 21h7"/>',
  tag: '<rect x="4.5" y="2" width="15" height="20" rx="3.5"/><path d="M8 6.5h8v8H8zM10.5 18h3"/>',
  history: '<path d="M3.5 11a8.6 8.6 0 1 1 1.4 5M3 5.5V11h5.5M12 7.5V12l3 2"/>',
  globe: '<circle cx="12" cy="12" r="9.25"/><ellipse cx="12" cy="12" rx="4.1" ry="9.25"/><path d="M3 12h18"/>',
  help: '<circle cx="12" cy="12" r="9.3"/><path d="M9.2 9.3a2.86 2.86 0 1 1 4.4 2.4c-1 .7-1.6 1-1.6 2.2M12 17h.01"/>',
  bluetooth: '<path d="M6 6 18 17l-6 5V2l6 5L6 18"/>',
  disconnect: '<path d="M12 16v6l5-4M5 18l4-4M12 8V2l6 5-3 2.7M3 3l18 18"/>',
  down: '<path d="m6 9 6 6 6-6"/>',
  right: '<path d="m9.5 6 6 6-6 6"/>',
  left: '<path d="m14.5 6-6 6 6 6"/>',
  previous: '<path fill="currentColor" stroke="none" d="M18 5a1.1 1.1 0 0 0-1.7-.9L6 11.2V5a1 1 0 0 0-2 0v14a1 1 0 0 0 2 0v-6.2l10.3 7.1A1.1 1.1 0 0 0 18 19Z"/>',
  next: '<path fill="currentColor" stroke="none" d="M6 5a1.1 1.1 0 0 1 1.7-.9L18 11.2V5a1 1 0 0 1 2 0v14a1 1 0 0 1-2 0v-6.2L7.7 19.9A1.1 1.1 0 0 1 6 19Z"/>',
  upload: '<path d="M12 16V3m-5.5 5.5L12 3l5.5 5.5M3 15v3.5A2.5 2.5 0 0 0 5.5 21h13a2.5 2.5 0 0 0 2.5-2.5V15"/>',
  download: '<path d="M12 15V3M7 10l5 5 5-5M4 15v3a2.5 2.5 0 0 0 2.5 2.5h11A2.5 2.5 0 0 0 20 18v-3"/>',
  send: '<path d="M3.6 9.6 20 3a.8.8 0 0 1 1 1L14.4 20.4c-.3.9-1.5.8-1.8.1l-2.8-6.3-6.3-2.8c-.7-.3-.8-1.5.1-1.8ZM10 14l6-6"/>',
  text: '<path d="M4.5 8V4.5h15V8M12 5v14.5M8.5 19.5h7"/>',
  pattern: '<rect x="3" y="3" width="7" height="7" rx="1.6"/><rect x="14" y="14" width="7" height="7" rx="1.6"/><circle cx="17.5" cy="6.5" r="3.5"/><circle cx="6.5" cy="17.5" r="3.5"/>',
  refresh: '<path d="M20 10a8.5 8.5 0 0 0-14.6-4L3 9M3 4v5h5M4 14a8.5 8.5 0 0 0 14.6 4l2.4-3m0 5v-5h-5"/>',
  undo: '<path d="M3 5v5h5M3.2 10a9 9 0 1 1 1.2 7"/>',
  expand: '<path d="M4 9V5q0-1 1-1h4m6 0h4q1 0 1 1v4m0 6v4q0 1-1 1h-4m-6 0H5q-1 0-1-1v-4"/>',
  shrink: '<path d="M9 4v4q0 1-1 1H4m11-5v4q0 1 1 1h4M4 15h4q1 0 1 1v4m11-5h-4q-1 0-1 1v4"/>',
  info: '<circle cx="12" cy="12" r="9.1"/><path d="M12 16.3v-5M12 7.6v.35"/>',
  flip: '<path d="M3 10V6.7c0-1 .8-1.7 1.7-1.7h14.6c1 0 1.7.7 1.7 1.7V10M12 17c-6 0-10-1.6-10-3.5M22 13.5c0 1-2 2.5-5 3M9.5 14l3 3-3 3"/>',
  crop: '<path d="M6 3v13.2c0 .9.7 1.8 1.8 1.8H21M3 6h13.2C17.3 6 18 6.8 18 7.8V21"/>',
  close: '<path d="m6 6 12 12M18 6 6 18"/>',
  play: '<path fill="currentColor" stroke="none" d="M6 4.8c0-1.3 1.3-2 2.4-1.3l11.3 7.1c1.1.7 1.1 2.1 0 2.8L8.4 20.5C7.3 21.2 6 20.5 6 19Z"/>',
  pause: '<path d="M8.5 5v14m7-14v14" stroke-width="4"/>',
  check: '<path d="m4 12 5 5L20 6"/>',
  clock: '<circle cx="12" cy="12" r="9"/><path d="M12 6.5V12l3 2"/>',
  bolt: '<path d="M14 2 4 14h7l-1 8 10-12h-7Z"/>',
  power: '<path d="M7 5.4a8.4 8.4 0 1 0 10 0M12 2v9"/>',
  bell: '<path d="M4 17h16l-1.7-3.3V10A6.3 6.3 0 0 0 5.7 10v3.7ZM10 20a2.4 2.4 0 0 0 4 0M12 2v1.5"/>',
  trash: '<path d="M3 6h18M9 6V3h6v3M6 6l1 14a1 1 0 0 0 1 1h8a1 1 0 0 0 1-1l1-14m-8 4v7m4-7v7"/>',
  shuffle: '<path d="M3 6h1c7 0 8 12 14 12h3M3 18h1c6 0 8-12 14-12h3M18 3l3 3-3 3m0 6 3 3-3 3"/>',
  order: '<path d="M3 6h15m-3-3 3 3-3 3M3 13h12M3 19h17"/>',
  sun: '<circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1 1m12 12 1 1M5 19l1-1M18 6l1-1"/>',
  stack: '<path d="m3 7 9-4 9 4-9 4ZM3 12l9 4 9-4M3 17l9 4 9-4"/>',
  arrow: '<path d="M4 12h16m-6-6 6 6-6 6"/>',
  compare: '<rect x="3" y="4.5" width="18" height="15" rx="3"/><path d="M12 2v20M16 8h1m-1 4h1m-1 4h1"/>',
  alert: '<path d="M10.6 4.1a1.6 1.6 0 0 1 2.8 0l8 14A1.6 1.6 0 0 1 20 20.5H4a1.6 1.6 0 0 1-1.4-2.4ZM12 9v4m0 3v.1"/>',
  plus: '<path d="M5 12h14M12 5v14"/>',
  minus: '<path d="M5 12h14"/>',
};

export function setIcon(host, name) {
  if (!host || !Object.hasOwn(glyphs, name)) return;
  host.dataset.icon = name;
  host.setAttribute("aria-hidden", "true");
  host.innerHTML = `<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">${glyphs[name]}</svg>`;
}

export function insertIcons(root = document) {
  for (const host of root.querySelectorAll("[data-icon]")) setIcon(host, host.dataset.icon);
}
