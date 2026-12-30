# OpenSlideTag 網頁控制台

不用裝 App，用瀏覽器的 Web Bluetooth 直接控制 SlideTag（XT 協定）。

## 啟動

```sh
cd web
npm start
```

然後用 Chrome / Edge 開 http://localhost:8787

Web Bluetooth 只能在安全上下文運作：`localhost` 或 https 才行，
直接開檔案（file://）連不到藍牙。

## 之後可部署

本頁是純靜態檔案（`index.html` / `app.js` / `styles.css`），可放 GitHub Pages
或其他 https 靜態空間，手機就能用 Android Chrome 直接開，不必本機伺服器。
本機開發仍以 `npm start` 的 localhost 為準。

## 使用

1. 按一下 SlideTag 背面按鈕喚醒它，手機藍牙先關掉避免搶連。
2. 按「連線到 SlideTag」，在系統清單選它。
3. 傳圖：選圖片 →「轉成六色預覽」→ 選槽位/模式 →「上傳到裝置」。
   也可以用「快速產生」的六色塊、條紋、棋盤和文字卡先試。
4. 裝置功能：時間同步、響鈴找裝置、刷新、輪播順序/隨機、顯示/刪除槽位、
   維持喚醒（每 45 秒時間同步）、重新啟動。

## 注意

- iPhone 的 Safari 不支援 Web Bluetooth；要用桌機或 Android 的 Chrome/Edge。
- 韌體刷寫不在本頁功能內，請用專案 tools 的流程並自負風險。
- 本頁只與你自己的裝置互通，協定出處見專案 `docs/04`。
