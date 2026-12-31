# OpenSlideTag e-paper studio

[繁體中文](#繁體中文) · [OpenSlideTag](../README.md)

Crop a photo, preview it on a 240 × 240 six-color display and send it to your KODAK SlideTag (STK01) over Web Bluetooth. You can edit images, save PNGs and use the simulator without a tag.

**[Open the studio](https://hypery11.github.io/openslidetag/?lang=en)** · [Try the simulator](https://hypery11.github.io/openslidetag/?lang=en&demo=1) · [Transfer guide](https://hypery11.github.io/openslidetag/kodak-slidetag.html) · [繁中教學](https://hypery11.github.io/openslidetag/kodak-slidetag-zh-hant.html)

## Run locally

Run this from the project root with Node.js and npm. The server uses built-in modules, so there’s nothing to install.

```sh
npm --prefix web start
```

Open [localhost:8787](http://localhost:8787/). You can also serve the static files under `web/` over HTTPS. Keep the relative paths to the scripts and images intact. Opening `index.html` directly via `file://` won’t load the editor correctly.

The studio follows your browser’s language preferences, with English as the fallback. The language menu offers English, Traditional Chinese and **Use browser language**. It stores a manual selection locally when the browser allows it.

Use `?lang=en` or `?lang=zh` to share a link in either language without overwriting saved preferences. Add `&demo=1` to start in the simulator. The link never pairs with a tag or writes to hardware.

## Edit and preview

- **Image** — Choose a sample or drop, paste or select up to 12 images. The studio starts with a centered square crop. Use **Crop image** to pan, zoom or rotate, then **Apply**. Drag thumbnails to reorder them or use the move buttons on a phone. Switching to samples keeps your imports.
- **Text** — Choose Badge, Ticket or Monochrome, then enter a title and up to three lines. Keep sensitive information off a tag that others can read.
- **Patterns** — Use color swatches, stripes or a checkerboard to check color and orientation.
- **Compare and export** — Drag the divider between the original and six-color preview. Try **Dithering** for photos. **Save PNG** exports the same pixels used for transfer, without the simulated case.
- **Controls** — Swipe the tag or use the arrow keys to change photos. In crop mode the arrow keys nudge the image and Shift increases the step size. Escape closes comparisons, zoom and dialogs. Animations respect reduced motion preferences.

The case, back view, slideshow and refresh animations are simulations. The real display’s colors and refresh time depend on the panel and viewing conditions.

## Try a transfer without hardware

1. Choose **Connect device** → **Try simulator**.
2. Select an image in **Studio**, pick a slot from 0 to 11 and choose **Send to simulator**. **Send all** uses consecutive slots starting at your selection.
3. Open **Device** to inspect the thumbnails, show or delete an image, simulate a ring or change the slideshow order. The simulator never requests Bluetooth access.
4. Choose **Exit simulator** to disconnect. Simulated slots live in the current page and disappear on reload.

## Connect your own tag

1. Use a browser with Web Bluetooth on a desktop or Android over HTTPS or `localhost`. Disconnect other apps from the tag and press its back button once to wake it.
2. Choose **Connect device** → **Choose Bluetooth device** and select your own SlideTag. Pairing alone won’t upload an image.
3. Choose an image, slot, display mode and speed. **Only overwrite slots you can spare.** Select **Send to device**, confirm and keep the tab open. If the connection is unreliable, try **Stable**. Check the panel before retrying an interrupted transfer.
4. **Device** only shows thumbnails for transfers confirmed in this session. A slot without a thumbnail may contain a photo. **Keep awake** syncs the clock every 45 seconds until disabled or disconnected.

Photos are processed locally. **Activity** keeps up to 200 events in this tab, including possible device names and packet data. Check screenshots before sharing. Reloading clears the photos, text, simulated slots and activity history.

**Star on GitHub** opens the [project repository](https://github.com/hypery11/openslidetag) in a new tab. Choose **Star** there to save it. The studio doesn’t request GitHub permissions. The button uses [GitHub’s official Invertocat](https://brand.github.com/foundations/logo) to identify the link.

The [star animation](guide/star-preview-en.gif) plays shortly after the studio opens. Changing a photo, saving a PNG or completing a transfer can replay it. Rapid actions share a 3.2-second cooldown. Two follow-up cues are scheduled at random intervals, even while you’re using the studio. Opening the repository stops these prompts for the current page. Reduced motion keeps the star still.

Use the editor only with devices you own or have permission to operate. It cannot flash firmware. See the [protocol notes](../docs/04-ble-protocol-reverse.md) for details.

## Hosting and search indexing

If you host a copy, replace the production site URLs in `index.html`, both `kodak-slidetag*.html` pages and `sitemap.xml` with your HTTPS base URL including the trailing slash. Keep separate guide URLs for each language and leave language and simulator query strings out of the sitemap.

The [Pages workflow](../.github/workflows/pages.yml) accepts an optional repository variable named `PAGES_GOOGLE_SITE_VERIFICATION`. For [Google’s HTML file verification](https://support.google.com/webmasters/answer/9008080?hl=en), use the single line from your own verification file. This value is public on the deployed site. Leave it empty to skip verification. Never put passwords or API keys in it.

## 繁體中文

[English](#openslidetag-e-paper-studio) · [專案首頁](../README.zh-Hant.md)

在瀏覽器編排 240 × 240 像素的六色畫面、預覽鑰匙圈外觀，或透過 Web Bluetooth 傳送到自己的 KODAK SlideTag（STK01）。編輯、下載 PNG 和使用模擬裝置都不需要實機。

[線上工作室](https://hypery11.github.io/openslidetag/?lang=zh) · [直接試用模擬裝置](https://hypery11.github.io/openslidetag/?lang=zh&demo=1) · [傳圖教學](https://hypery11.github.io/openslidetag/kodak-slidetag-zh-hant.html) · [English guide](https://hypery11.github.io/openslidetag/kodak-slidetag.html)

### 本機啟動

在專案根目錄執行下列命令。開發伺服器使用 Node.js 內建模組，無須安裝套件。

```sh
npm --prefix web start
```

開啟 [localhost:8787](http://localhost:8787/)。也可以把 `web/` 內的靜態檔案放在 HTTPS 網站，保留 JS 模組和圖片的相對路徑。直接用 `file://` 開啟無法正常載入工作室。

介面依瀏覽器偏好順序選擇繁體中文或英文，找不到對應語系時使用英文。右上角可以切換語言或恢復「跟隨瀏覽器」。手動選擇會儲存在本機。若瀏覽器禁止儲存，選擇只在當前頁面生效。

分享網址可帶 `?lang=zh` 或 `?lang=en` 指定開啟時的語言，不會改寫瀏覽器儲存的偏好。加上 `demo=1` 可直接進入模擬裝置，例如 `?lang=en&demo=1`。這些網址不會自動連線或寫入實機。

按「在 GitHub 收藏」會另開[專案頁](https://github.com/hypery11/openslidetag)，在該頁按 **Star** 即可收藏。工作室不會要求 GitHub 帳號授權。按鈕使用 [GitHub 官方 Invertocat 標誌](https://brand.github.com/foundations/logo)。

開啟工作室約半秒後就能看到[星星動畫](guide/star-preview-zh.gif)。切換照片、儲存 PNG 或完成傳圖也能觸發，連續操作時每 3.2 秒最多播放一次。另有兩次隨機提示，不必停下操作。開啟專案連結後，這一頁就會停止自動提示。開啟「減少動態效果」時，星星會保持靜止。

### 自行部署與搜尋收錄

部署到其他網址時，請把 `index.html`、兩份 `kodak-slidetag*.html` 和 `sitemap.xml` 內的正式站點網址改成自己的 HTTPS 前綴，保留結尾的斜線。中英文教學各有獨立網址，分享用的語言與模擬器參數不列入網站地圖。

[Pages 工作流程](../.github/workflows/pages.yml)讀取選用的儲存庫變數 `PAGES_GOOGLE_SITE_VERIFICATION`。若要使用 [Google Search Console 的 HTML 檔案驗證](https://support.google.com/webmasters/answer/9008080?hl=zh-Hant)，請只填入自己網站驗證檔的完整單行文字。這段文字會公開在部署後的網站。留空即可略過，毋須提供帳號密碼或 API 金鑰。

### 編輯與預覽

- **圖片**　點選範例，或選取、拖入、貼上自己的圖片。每批最多 12 張，匯入時預設從中央裁成正方形。按「調整裁切」可拖曳、縮放或旋轉，按「套用」才會更新成品。桌面可拖曳縮圖排序，手機可用前後移動按鈕。切回範例不會清空照片。
- **文字卡**　選擇識別證、車票或黑白樣式，輸入標題與三行文字。避免把敏感資訊印在鑰匙圈上。
- **測試圖**　用六色塊、直條、橫條和棋盤檢查顏色與方向。
- **比較與輸出**　開啟比較工具後，拖曳分隔線查看左側原圖和右側六色結果。照片可開啟抖色保留明暗層次。下載的 PNG 只包含六色畫面，和傳送資料取自同一組像素。
- **操作**　在裝置上左右滑動或按方向鍵換圖。裁切時按方向鍵微調，按住 Shift 可加大步距。按 Esc 離開比較、放大預覽或對話框。頁面遵循系統的減少動態效果偏好。

外殼、翻面、模擬輪播和刷新動畫只用於預覽。實際顯色與刷新時間會受面板和環境影響。

### 先用模擬裝置試傳

1. 按「連線裝置」，再按「體驗模擬裝置」。狀態會顯示「模擬裝置」。
2. 在「工作室」選一張圖，指定槽位 0–11，按「傳送至模擬裝置」。匯入多張圖時，「全部傳送」會從選定槽位依序寫入。
3. 到「裝置管理」檢視縮圖，試用顯示、刪除、響鈴動畫或輪播順序。模擬操作不會呼叫藍牙。
4. 按「結束模擬」可回到未連線狀態。模擬槽位只保留在本頁記憶體，重新整理後會清空。

### 連線到自己的裝置

1. 在支援 Web Bluetooth 的桌面或 Android 瀏覽器中，透過 HTTPS 或 `localhost` 開啟工作室。按一下 SlideTag 背面按鍵喚醒裝置，先中斷其他應用程式的連線。
2. 按「連線裝置」和「選擇藍牙裝置」，在系統清單中選取自己的 SlideTag。選取裝置不會自動上傳。
3. 選好圖片、槽位、顯示模式與速度，再按「上傳到裝置」。確認可以覆寫目標槽位，傳輸期間保持頁面開啟。若傳輸不穩定，改用「穩健」。中途斷線時，先檢查實機畫面再決定是否重傳。
4. 「裝置管理」只會為本次已確認傳送的圖片顯示縮圖。沒有縮圖的實機槽位仍可能已有圖片。「維持喚醒」會每 45 秒同步一次時間，直到關閉或斷線。

影像處理在瀏覽器內完成。「活動紀錄」保留本頁最近 200 筆事件，可能包含裝置名稱與封包內容，分享截圖前請先檢查。重新整理會清除照片、文字、模擬槽位與紀錄。協定說明見[第 4 章](../docs/04-ble-protocol-reverse.md)。限自有或獲授權的裝置，本頁不提供韌體刷寫。
