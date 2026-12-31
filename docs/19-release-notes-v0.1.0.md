# OpenSlideTag v0.1.0

**First public release · December 30, 2026**

Use a browser with Web Bluetooth to send photos, text cards and test images to your KODAK SlideTag (STK01). The editor processes images locally and works in English and Traditional Chinese.

[Open the current studio](https://hypery11.github.io/openslidetag/?lang=en) · [Try the current simulator](https://hypery11.github.io/openslidetag/?lang=en&demo=1) · [Source for v0.1.0](https://github.com/hypery11/openslidetag/tree/v0.1.0) · [繁體中文](#繁體中文)

## Highlights

- **Browser editor** — Choose a slot from 0 to 11, send a batch of images, set up a slideshow, sync the clock, ring your tag or keep it awake.
- **Python tools** — Convert images to 240 × 240 six-color frames offline, scan for BLE devices and transfer images.
- **Engineering notes** — The Traditional Chinese chapters document public filings, app and firmware observations, protocol behavior and device tests.
- **Prototype** — Host tests cover the XTEK codec, gallery, BLE receiver, display driver, independent finder and application state machine. The repository includes an nRF52840 port, Zephyr skeleton and parts list.

## Try the release locally

From the project root, run `npm --prefix web start` and open [localhost:8787](http://localhost:8787/) in a browser with Web Bluetooth. Disconnect other apps from the tag, press its back button to wake it and connect. Try a six-color test pattern in a slot you can safely overwrite.

## Limitations

Custom hardware still needs board testing and power measurements. Our STK01 sample did not respond to the NFC test. OpenSlideTag has no Apple Find My or Google Find Hub certification or integration.

## 繁體中文

[English](#openslidetag-v010) · 2026-12-30

首個公開版本。倉庫：https://github.com/hypery11/openslidetag
網頁控制台：https://hypery11.github.io/openslidetag/

### 這版有什麼

- **網頁控制台（免裝 App）**：用 Chrome/Edge 的 Web Bluetooth 直接控制你的
  KODAK SlideTag（STK01）。傳照片、文字卡與測試圖，選 12 個槽位、設定輪播、
  時間同步、響鈴找裝置、維持喚醒、批次上傳多張照片。中英雙語介面，可部署到
  GitHub Pages，也能安裝成 PWA。
- **Python 工具**：離線把照片轉成 240×240 六色幀、BLE 掃描與傳圖、韌體分析起手式。
- **逆向文件全集**：從 FCC、APK、韌體到 BLE 協定的乾淨室逆向記錄（docs/01–18），
  含工廠 AT 指令、FMNA 架構與 NFC 未啟用的完整判讀。
- **自製韌體主機端邏輯**：XTEK 編解碼、圖庫儲存、BLE 收包、Spectra 6 驅動、
  自有尋物與主流程，皆有主機測試並與 Python 參考實作比對；nRF52840 平台介面
  與 Zephyr 骨架已備，上板驗證進行中。
- **硬體打樣清單**：BOM 與開發驗證組合（nRF52840 DK + Spectra 6 面板）。

### 已知邊界

- 未取得 Apple Find My 或 Google Find Hub 認證，不宣稱相容這兩家尋物網路；
  自有尋物只在自製韌體內運作。
- STK01 的 NFC 在零售機上未測得回應（見 docs/03），藍牙無法啟用它。
- 自製硬體尚未上板，所有耗電與刷新數據待實測。

### 開始使用

1. `cd web && npm start`，用 Chrome 開 http://localhost:8787
2. 按一下 SlideTag 背面按鈕喚醒，關掉手機藍牙。
3. 點「連線到 SlideTag」，先用「六色塊」試傳一張。
