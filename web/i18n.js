// Simplified and Traditional Chinese preferences share the Traditional Chinese UI.
const copy = {
  title: ["免裝 App，傳照片到你的 KODAK SlideTag", "Upload photos to your KODAK SlideTag"],
  description: ["用瀏覽器裁切照片、預覽六色電子紙效果，透過 Web Bluetooth 傳到自己的柯達 KODAK SlideTag（STK01）。免裝 App、免註冊，沒有實機也能試用模擬裝置。", "Send photos to your KODAK SlideTag (STK01) over Web Bluetooth. Crop and preview six colors in your browser. Try the simulator without a tag, app or account."],
  compatible: ["適用 KODAK SlideTag", "For KODAK SlideTag"],
  star: ["在 GitHub 收藏", "Star on GitHub"],
  starShort: ["收藏", "Star"],
  starHint: ["在 GitHub 收藏 OpenSlideTag（另開分頁後按 Star）", "Star on GitHub · Choose Star in the new tab to save OpenSlideTag"],
  starAction: ["在新分頁按 Star 即可收藏", "Choose Star in the new tab."],
  guideLabel: ["適用 KODAK SlideTag 的傳圖教學（另開分頁）", "For KODAK SlideTag owners · Photo guide (opens in a new tab)"],
  navigation: ["主選單", "Main navigation"],
  studio: ["工作室", "Studio"],
  device: ["裝置管理", "Device"],
  activity: ["活動紀錄", "Activity"],
  help: ["使用指南", "Quick guide"],
  language: ["切換語言", "Change language"],
  changeLocale: ["繁中 · 切換語言", "EN · Change language"],
  auto: ["跟隨瀏覽器", "Use browser language"],
  connect: ["連線裝置", "Connect device"],
  disconnect: ["中斷連線", "Disconnect"],
  disconnected: ["未連線", "Not connected"],
  connected: ["已連線", "Connected"],
  connecting: ["連線中…", "Connecting…"],
  simulated: ["模擬裝置", "Simulator"],
  leaveSim: ["結束模擬", "Exit simulator"],
  stage: ["裝置預覽", "Device preview"],
  preview: ["電子紙六色模擬畫面", "Simulated six-color e-paper display"],
  compare: ["拖曳比較原圖與六色預覽", "Compare original and six-color preview"],
  compareRatio: ["調整原圖顯示比例", "Original image percentage"],
  seeInk: ["檢視六色預覽", "Show six-color preview"],
  original: ["原圖　／　六色", "Original  /  Six inks"],
  refreshPreview: ["模擬電子紙刷新", "Simulate an e-paper refresh"],
  expand: ["放大預覽", "Expand preview"],
  collapse: ["收合預覽", "Close expanded view"],
  flip: ["翻到背面", "View back"],
  front: ["翻到正面", "View front"],
  prev: ["上一張", "Previous slide"],
  next: ["下一張", "Next slide"],
  play: ["模擬輪播", "Play slides"],
  pause: ["暫停輪播", "Pause slides"],
  shell: ["模擬外殼顏色", "Preview case color"],
  graphite: ["石墨黑", "Graphite"],
  ivory: ["月光白", "Porcelain"],
  sunshine: ["向日葵黃", "Sunflower"],
  cherry: ["朱砂紅", "Vermilion"],
  sixInk: ["黑、白、黃、紅、藍、綠六色", "Six inks, black, white, yellow, red, blue and green"],
  download: ["下載 PNG", "Save PNG"],
  savedPNG: ["已匯出 240 × 240 六色 PNG", "Exported a 240 × 240 six-color PNG"],
  editor: ["畫面編輯", "Display editor"],
  reset: ["重設編輯內容", "Reset editor"],
  resetText: ["將照片、文字和傳送設定還原為初始狀態。裝置上的圖片不會改變。", "Reset images, text and transfer settings to their defaults. Images on your tag won’t change."],
  resetDone: ["編輯內容已重設", "Editor reset"],
  contentType: ["內容類型", "Content type"],
  image: ["圖片", "Image"],
  text: ["文字卡", "Text"],
  pattern: ["測試圖", "Patterns"],
  browse: ["選擇圖片", "Choose images"],
  dropHint: ["或拖曳至此", "or drop here"],
  dropNow: ["放開以匯入圖片", "Drop to import"],
  formats: ["JPG、PNG、WebP · 最多 12 張", "JPG, PNG, WebP · Up to 12 images"],
  paste: ["剪貼簿圖片", "Pasted image"],
  samples: ["精選範例", "Sample images"],
  photos: ["我的圖片", "Your images"],
  earlier: ["將這張圖片往前移", "Move this image earlier"],
  later: ["將這張圖片往後移", "Move this image later"],
  removePhoto: ["移除圖片", "Remove image"],
  removeConfirm: ["移除第 {n} 張圖片？", "Remove image {n}?"],
  removeInfo: ["只會從本頁移除這張圖片與裁切設定。原始檔和裝置上的圖片不受影響。", "This removes the image and crop from this tab. The original file and any slides on your tag will stay intact."],
  reordered: ["已移到第 {n} 張", "Moved to position {n}"],
  replace: ["更換圖片", "Replace images"],
  loading: ["正在處理圖片…", "Processing images…"],
  imageError: ["無法讀取圖片，請改用 JPG、PNG 或 WebP。", "Couldn’t read that image. Try a JPG, PNG or WebP file."],
  tooMany: ["一次最多匯入 12 張圖片，請重新選擇。", "Choose up to 12 images at a time."],
  imported: ["已匯入 {count} 張圖片", "Imported {count} {images}"],
  sampleError: ["範例圖載入失敗，仍可匯入自己的照片。", "Sample images couldn’t load. You can still use your own photos."],
  mtFuji: ["富士日出", "Fuji sunrise"],
  luckyCat: ["花間黑貓", "Cat in bloom"],
  sail: ["夏日揚帆", "Summer sails"],
  flower: ["白雛菊", "White daisies"],
  lemon: ["檸檬靜物", "Lemon still life"],
  valley: ["山谷小屋", "Valley retreat"],
  dither: ["六色抖色", "Dithering"],
  ditherTip: ["照片開啟抖色可保留明暗層次。線條、文字和色塊建議關閉。", "Turn on for smoother tones in photos. Leave off for clean lines, text and flat colors."],
  crop: ["調整裁切", "Crop image"],
  cropTip: ["拖曳或用方向鍵移動照片。調整縮放可改變取景範圍。", "Drag or use arrow keys to frame the photo. Adjust the slider to zoom."],
  zoom: ["縮放", "Zoom"],
  rotate: ["逆時針旋轉 90°", "Rotate left 90°"],
  resetCrop: ["重設取景", "Reset crop"],
  applyCrop: ["套用", "Apply"],
  cardStyle: ["文字卡樣式", "Card style"],
  badge: ["識別證", "Badge"],
  ticket: ["車票", "Ticket"],
  plain: ["黑白", "Monochrome"],
  cardTitle: ["標題", "Title"],
  cardLine1: ["第一行", "Line 1"],
  cardLine2: ["第二行", "Line 2"],
  cardLine3: ["第三行", "Line 3"],
  cardExample0: ["旅人", "WANDERER"],
  cardExample1: ["台北 → 京都", "Taipei to Kyoto"],
  cardExample2: ["我的隨身行李", "Cabin luggage"],
  cardExample3: ["謝謝你的幫忙", "Thanks for finding me"],
  liveText: ["文字會即時顯示在預覽上。請避免填入敏感資料。", "Text updates live in the preview. Keep sensitive details off your tag."],
  sixcolor: ["六色塊", "Six colors"],
  stripes_v: ["紅直條", "Red stripes"],
  stripes_h: ["藍橫條", "Blue stripes"],
  checker: ["黑白棋盤", "Checkerboard"],
  patternTip: ["在實機上檢查顏色、方向與細節。預覽會因螢幕和光線而與實機略有不同。", "Check colors, orientation and detail on your tag. The physical screen may look different under ambient light."],
  slot: ["儲存槽位", "Target slot"],
  slotNo: ["槽位 {slot}", "Slot {slot}"],
  slotFull: ["槽位 {slot}，已有圖片", "Slot {slot}, occupied"],
  slotEmpty: ["槽位 {slot}，空白", "Slot {slot}, empty"],
  mode: ["顯示模式", "Display mode"],
  album: ["相簿", "Album"],
  appMode: ["App 顯示", "App display"],
  slides: ["輪播", "Slideshow"],
  countdown: ["倒數", "Countdown"],
  interval: ["輪播間隔", "Slideshow interval"],
  unset: ["未指定", "Unspecified"],
  interval1: ["間隔 1", "Interval 1"],
  interval2: ["間隔 2", "Interval 2"],
  interval3: ["間隔 3", "Interval 3"],
  target: ["倒數目標時間", "Countdown target"],
  invalidTarget: ["請選擇有效的未來時間。", "Choose a valid time in the future."],
  pace: ["傳輸速度", "Transfer speed"],
  stable: ["穩健 · 30 ms", "Stable · 30 ms"],
  fast: ["快速 · 8 ms", "Fast · 8 ms"],
  turbo: ["實驗 · 3 ms", "Experimental · 3 ms"],
  turboWarning: ["3 ms 曾出現掉包，傳輸失敗時請調回快速或穩健。", "Packets can drop at 3 ms. Switch to Fast or Stable if a transfer fails."],
  send: ["上傳到裝置", "Send to device"],
  sendVirtual: ["傳送至模擬裝置", "Send to simulator"],
  batch: ["全部傳送", "Send all"],
  metadata: ["{size} KB　·　{pages} 頁　·　預估 {seconds} 秒", "{size} KB　·　{pages} {pageWord}　·　~{seconds} s"],
  oneAtATime: ["請等目前的操作完成。", "Wait for the current action to finish."],
  noRoom: ["從槽位 {slot} 開始只能再放 {room} 張，請選擇較前面的槽位。", "Only {room} {images} fit from slot {slot}. Pick an earlier starting slot."],
  previewFirst: ["請先選擇圖片或輸入文字。", "Choose an image or add some text first."],
  sync: ["同步時間", "Sync time"],
  ring: ["響鈴尋物", "Ring tag"],
  refresh: ["更新畫面", "Refresh"],
  slots: ["裝置槽位", "Device slots"],
  show: ["顯示圖片", "Show slide"],
  delete: ["刪除圖片", "Delete slide"],
  slideOrder: ["輪播順序", "Slide order"],
  sequential: ["依序播放", "In order"],
  shuffle: ["隨機播放", "Shuffle"],
  restart: ["重新啟動", "Restart device"],
  awake: ["維持喚醒", "Keep awake"],
  awakeInfo: ["開啟後每 45 秒同步一次時間，直到關閉或斷線。", "Syncs the time every 45 seconds until turned off or disconnected."],
  awakeOn: ["已開啟維持喚醒", "Keep awake is on"],
  awakeOff: ["已關閉維持喚醒", "Keep awake is off"],
  deviceTip: ["連線到自己的 SlideTag，或先用模擬裝置體驗操作。", "Pair your SlideTag or try the controls on a virtual tag."],
  deviceLinked: ["僅顯示本次成功傳送的縮圖，無法讀取裝置原有的圖片。", "Only slides sent this session have thumbnails. Images already on the tag can’t be read back."],
  virtualTip: ["只在本頁模擬按鍵與槽位，重新整理網頁後清除。不會傳送藍牙資料。", "Local controls and slots only. Reloading clears them. No Bluetooth data is sent."],
  simulate: ["體驗模擬裝置", "Try simulator"],
  simulationStarted: ["已啟用本機模擬，未連線到實機。", "Simulator on. No physical tag connected."],
  simulationStopped: ["已結束模擬", "Simulator closed"],
  simulatedAction: ["模擬 · {action}", "Simulated · {action}"],
  simulatedSlot: ["模擬槽位 {slot}", "Virtual slot {slot}"],
  emptySlot: ["模擬槽位 {slot} 是空的，請先從工作室傳送圖片。", "Virtual slot {slot} is empty. Send an image from Studio first."],
  deleteConfirm: ["刪除槽位 {slot} 的圖片？", "Delete the slide in slot {slot}?"],
  deleteInfo: ["刪除後無法復原。請先確認槽位。", "This cannot be undone. Check the slot before deleting."],
  restartConfirm: ["重新啟動這台裝置？", "Restart this device?"],
  restartInfo: ["重新啟動會中斷目前的連線。", "The current connection will end."],
  restartSent: ["已送出重新啟動指令，請確認裝置狀態。", "Restart requested. Check your device."],
  confirmed: ["{action}成功", "{action} confirmed"],
  commandUnclear: ["「{action}」未收到確認，請查看裝置。", "No confirmation for “{action}”. Check your tag."],
  commandFailed: ["指令失敗。請喚醒裝置後再試。", "Command failed. Wake your tag and try again."],
  all: ["全部", "All"],
  protocol: ["通訊封包", "Packets"],
  errors: ["錯誤", "Errors"],
  clear: ["清除紀錄", "Clear activity"],
  logFilter: ["篩選紀錄", "Filter activity"],
  logInfo: ["只保留本頁最近 200 筆紀錄，重新整理後清除。", "The latest 200 events stay in this tab until you reload."],
  noLog: ["目前沒有紀錄", "No events to show"],
  ready: ["工作室已就緒，可離線預覽。", "Studio ready. Preview works without a tag."],
  close: ["關閉", "Close"],
  cancel: ["取消", "Cancel"],
  connectTitle: ["連線到你的 KODAK SlideTag", "Connect to your KODAK SlideTag"],
  chooseDevice: ["選擇藍牙裝置", "Choose Bluetooth device"],
  localInfo: ["模擬功能只在本頁運作，重新整理後清除。", "The simulator runs in this tab and resets when you reload."],
  prepare: ["按一下 SlideTag 背面的按鈕喚醒裝置，並讓其他 App 先斷開連線。接著在藍牙清單中選取自己的 SlideTag。", "Press the button on the back of your SlideTag to wake it. Disconnect other apps, then choose your tag from the Bluetooth list."],
  secure: ["藍牙需要安全連線。請使用 HTTPS 或 localhost，也可以先試用模擬裝置。", "Bluetooth needs a secure connection. Open this page over HTTPS or localhost, or try the simulator."],
  unsupported: ["此瀏覽器沒有提供 Web Bluetooth。請使用桌機或 Android 的 Chrome 或 Edge，或先試用模擬裝置。", "Web Bluetooth is unavailable here. Try Chrome or Edge on desktop or Android, or use the simulator."],
  cancelled: ["未選擇裝置。喚醒 SlideTag 後可重新選取。", "No device selected. Wake your SlideTag and try again."],
  noPermission: ["無法使用藍牙。請檢查瀏覽器權限與系統藍牙設定。", "Bluetooth access denied. Check browser permissions and system Bluetooth settings."],
  connectError: ["無法連線。請確認選取的是 SlideTag，喚醒後重試。", "Couldn’t connect. Make sure you chose a SlideTag and wake it before retrying."],
  connectedTag: ["已連線至 {name}", "Connected to {name}"],
  linkLost: ["連線已中斷。請重新連線。", "Connection lost. Please reconnect."],
  writeFast: ["使用不需回應的寫入模式", "Using writes without response"],
  writeAck: ["使用需回應的寫入模式", "Using writes with response"],
  progress: ["傳輸進度", "Transfer progress"],
  sending: ["傳送中 · {n}/{count} · 槽位 {slot} · {pct}%", "Sending · {n}/{count} · Slot {slot} · {pct}%"],
  simSending: ["模擬傳送 · {n}/{count} · 槽位 {slot} · {pct}%", "Simulating · {n}/{count} · Slot {slot} · {pct}%"],
  confirmSend: ["傳送到槽位 {slot}？", "Send to slot {slot}?"],
  confirmBatch: ["依序傳送到槽位 {slot}–{end}？", "Send to slots {slot}–{end}?"],
  overwrite: ["將傳送 {count} 張圖片並覆寫所選槽位。請讓此頁保持開啟，避免鎖定螢幕。", "This will write {count} {images} over the selected slots. Keep this tab open and your screen unlocked."],
  sent: ["已傳送至槽位 {slot}，實機刷新約需 30 秒。", "Sent to slot {slot}. Allow about 30 seconds for the e-paper to refresh."],
  sentVirtual: ["已儲存在模擬槽位 {slot}", "Saved to virtual slot {slot}"],
  sentBatch: ["批次傳送完成，共 {count} 張", "Sent all {count} images"],
  simBatch: ["模擬傳送完成，共 {count} 張", "Simulated all {count} transfers"],
  failedBatch: ["批次停止，已確認 {done}/{count} 張", "Batch stopped. {done} of {count} confirmed"],
  startTransfer: ["槽位 {slot} · {mode} · XTEK {bytes} 位元組 · {pages} 頁", "Slot {slot} · {mode} · XTEK {bytes} bytes · {pages} {pageWord}"],
  bytesSent: ["已送完 {bytes} 位元組，耗時 {secs} 秒，等待裝置確認。", "Wrote {bytes} bytes in {secs} s. Waiting for confirmation."],
  smaller: ["寫入受限，改用 {chunk} 位元組分片重試。", "Write rejected. Retrying with {chunk}-byte chunks."],
  retry: ["重送本頁一次", "Retrying this page once"],
  notReady: ["裝置未確認槽位，已取消傳送。請喚醒裝置再試。", "Slot not confirmed. Wake your tag and retry."],
  ambiguous: ["未收到傳送確認。先查看裝置畫面再決定是否重試。", "Transfer not confirmed. Check your display before retrying."],
  transferFailed: ["傳送失敗。請確認連線，或調低傳輸速度後重試。", "Transfer failed. Check your connection or select a slower speed and retry."],
  helpImages: ["準備畫面", "Prepare a slide"],
  helpImagesInfo: ["選取範例、拖放或貼上照片，或建立文字卡。可拖曳縮圖調整順序。圖片只在瀏覽器轉成 240 × 240 六色。", "Choose a sample, drop or paste a photo, or type a card. Drag thumbnails to reorder. The browser converts images locally to 240 × 240 pixels in six colors."],
  helpSim: ["離線試用", "Try it offline"],
  helpSimInfo: ["左右滑動裝置或按方向鍵換圖，也可以播放輪播、翻面或更換外殼。用模擬裝置體驗槽位操作，不會改動實機。", "Swipe across the tag or use the arrow keys to change slides. Play a slideshow, flip the tag or change its case. Try the simulator to explore slots without writing to a real tag."],
  helpPair: ["連線到實機", "Pair your tag"],
  helpPairInfo: ["使用 HTTPS 或 localhost，在桌機或 Android 的 Chrome 或 Edge 開啟。按一下裝置背面按鈕並中斷其他 App 的連線。", "Use Chrome or Edge on desktop or Android over HTTPS or localhost. Wake the tag with its rear button and disconnect other apps."],
  helpSend: ["傳送到槽位", "Transfer a slide"],
  helpSendInfo: ["選擇可以覆寫的槽位與模式。批次傳送會依序寫入。傳送時保持網頁開啟，實機刷新約需 30 秒。", "Choose a slot you can overwrite and a display mode. Batches use consecutive slots. Keep this tab open. The physical display takes about 30 seconds to refresh."],
  cleanRoom: ["OpenSlideTag 是獨立開源專案，與 Kodak 及 RETO Production 無隸屬關係。限用於自有或獲授權的裝置。本頁不提供韌體刷寫。", "OpenSlideTag is an independent open-source project unaffiliated with Kodak or RETO Production. Use only with authorized devices. This page does not flash firmware."],
  gotIt: ["知道了", "Got it"],
};

const localeKey = "ost-lang";

export function detectLanguage(languages) {
  for (const code of languages) {
    const prefix = String(code).toLowerCase().split(/[-_]/)[0];
    if (prefix === "zh" || prefix === "en") return prefix;
  }
  return "en";
}

function preferred() {
  // Guide links open in their own language without overwriting a saved choice.
  const requested = new URLSearchParams(globalThis.location?.search).get("lang");
  if (requested === "zh" || requested === "en") return requested;
  try {
    const value = localStorage.getItem(localeKey);
    if (value === "en" || value === "zh") return value;
  } catch { /* Storage can be disabled in a private browsing session. */ }
  return "auto";
}

export let preference = preferred();
export let lang;

export function t(key, values = {}) {
  if (!Object.hasOwn(copy, key)) throw new Error(`Missing UI text: ${key}`);
  const words = copy[key][lang === "zh" ? 0 : 1];
  return words.replace(/\{(\w+)\}/g, (_, token) => {
    if (token === "images") return (values.count ?? values.room) === 1 ? "image" : "images";
    if (token === "pageWord") return values.pages === 1 ? "page" : "pages";
    return values[token] ?? "";
  });
}

export function localize(root = document) {
  for (const el of root.querySelectorAll("[data-i18n]")) el.textContent = t(el.dataset.i18n);
  for (const el of root.querySelectorAll("[data-label],[data-region]")) {
    el.setAttribute("aria-label", t(el.dataset.label || el.dataset.region));
  }
}

export function applyLanguage(choice) {
  if (choice) {
    preference = choice;
    const url = new URL(location.href);
    if (url.searchParams.has("lang")) {
      url.searchParams.delete("lang");
      history.replaceState(history.state, "", url);
    }
    try {
      if (choice === "auto") localStorage.removeItem(localeKey);
      else localStorage.setItem(localeKey, choice);
    } catch { /* Keep the in-memory choice. */ }
  }
  lang = preference === "auto"
    ? detectLanguage(navigator.languages?.length ? navigator.languages : [navigator.language])
    : preference;
  document.documentElement.lang = lang === "zh" ? "zh-Hant" : "en";
  document.querySelector('meta[name="description"]').content = t("description");
  for (const link of document.querySelectorAll("[data-guide]")) {
    link.href = lang === "zh" ? "kodak-slidetag-zh-hant.html" : "kodak-slidetag.html";
  }
  document.getElementById("langCode").textContent = lang === "zh" ? "繁中" : "EN";
  for (const el of document.querySelectorAll("[data-locale]")) {
    el.setAttribute("aria-pressed", el.dataset.locale === preference);
  }
  localize();
}
