# OpenSlideTag roadmap

[繁體中文](#繁體中文) · [OpenSlideTag](README.md)

These milestones describe the project’s goals. See the [changelog](CHANGELOG.md) for released versions. V1 focuses on tools for existing STK01 tags. Our own hardware is planned for V2.

## V1 complete

- [Python tools](tools/) produce a 240 × 240 six-color preview and a 28,800-byte frame. Offline tests check XTE and XTEK.
- The [studio](web/README.md) previews photos, text cards and test patterns locally. Web Bluetooth lets you choose a slot, send photos, configure a slideshow and ring the tag.
- [STK01 test notes](docs/11-test-plan.md) cover transfers, slideshows, deletion and slot reuse. Setting a countdown alone didn’t trigger an automatic display update in our test.

## V1.1 in progress

### Faster browser transfers

We’re testing how chunk size and write intervals affect transfer time, retries and reliability. These single measurements used the same tag and a 28,838-byte, 24-page XTEK image on December 30, 2026. The display took about 30 seconds more to refresh.

| Chunk size and interval | BLE transfer | Acknowledged |
| --- | ---: | --- |
| 244 B at 30 ms (previous default) | 3.74 s | Yes |
| 244 B at 8 ms (current default) | 1.07 s | Yes |
| 180 B at 8 ms | 1.55 s | Yes |
| 244 B at 5 ms | 0.69 s | No |
| 244 B at 3 ms | 0.41 s | No |

The default in the studio is **Fast** (8 ms). Try **Stable** (30 ms) if transfers fail. The studio can retry individual pages and slow down after errors. Shorter intervals remain experimental.

Next, repeat the transfers with the same tag, browser and images. Compare medians, retries and success rates. Time BLE and refresh separately, then check the physical display against the preview.

### GitHub Pages

The [studio](https://hypery11.github.io/openslidetag/?lang=en) and [photo guide](https://hypery11.github.io/openslidetag/kodak-slidetag.html) are live. The [Pages workflow](.github/workflows/pages.yml) deploys changes under `web/` on `main` and supports manual runs. Check the hosted simulator after deployment. Verify physical transfers separately on a tag with a spare slot.

## V2 planned

| Project | First prototype | What to verify |
| --- | --- | --- |
| Custom hardware | Connect a development board to the panel using the [hardware plan](hardware/README.md) and [firmware interfaces](firmware/README.md). | Receive an image, refresh the display and recover the gallery after power loss. Measure idle and refresh power before laying out a PCB. |
| Template engine | Start with a calendar and countdown that use the device clock. | Update across midnight without a phone, preserve settings after reboot and measure energy per update. |
| NFC pairing | Tap a phone to a custom prototype and confirm the target device. | Test pairing, cancellation, removal and re-pairing. Keep a BLE path for phones without NFC. |

Our [STK01 NFC test](docs/03-hardware-reverse.md) produced no response. Tap-to-pair is a proposal for our own prototype. Scope and timing depend on the hardware tests.

## 繁體中文

[English](#openslidetag-roadmap) · [專案首頁](README.zh-Hant.md)

這裡的版本代表開發里程碑。V1 聚焦既有 STK01 的互通工具，自製硬體排在 V2。各階段的實際變更見[變更記錄](CHANGELOG.md#繁體中文)。

### V1 已完成

- [Python 工具](tools/)可將照片轉為 240 × 240 六色預覽及 28,800 位元組的原始幀，並提供 XTE／XTEK 離線自檢。
- [網頁控制台](web/README.md#繁體中文)可在本機預覽照片、文字卡和測試圖，透過 Web Bluetooth 傳圖、選擇槽位、設定輪播與響鈴。
- STK01 的[實機測試](docs/11-test-plan.md)已記錄傳圖、輪播、刪除與重用槽位的結果。單靠設定倒數時間，測試時未觀察到畫面自動更新。

### V1.1 進行中

#### 網頁傳輸加速

調整傳輸時的分片大小和寫入間隔，目標是縮短傳圖時間，同時維持成功率與畫面完整性。

用同一台裝置、同一個瀏覽器和同一組圖片重複傳送，比較調整前後的傳輸時間中位數、重試次數及成功率。分開記錄 BLE 傳輸與電子紙刷新耗時，並核對面板顯示。

實測（2026-12-30，同一裝置、照片級 XTEK 28,838 bytes / 24 頁，單次量測）：

| 設定 | BLE 傳輸 | 確認回應 |
|---|---:|---|
| 244 B / 30 ms（舊） | 3.74 s | 成功 |
| 244 B / 8 ms（新，網頁預設） | 1.07 s | 成功 |
| 180 B / 8 ms | 1.55 s | 成功 |

電子紙刷新另需約 30 秒，不在此計時內。網頁另有穩健（30 ms）檔位、頁級重試與自適應降速。

244 B / 3 ms（0.41 秒）與 244 B / 5 ms（0.69 秒）皆未收到裝置確認，不能算作成功傳圖。單次量測不足以判斷所有裝置的穩定下限。日常建議使用快速（8 ms），連線不穩時改用穩健。極速仍是實驗選項。

#### GitHub Pages 上線

[線上工作室](https://hypery11.github.io/openslidetag/?lang=zh)和[傳圖教學](https://hypery11.github.io/openslidetag/kodak-slidetag-zh-hant.html)已上線。[部署工作流程](.github/workflows/pages.yml)在推送到 `main` 且有 `web/` 內的檔案變更時會自動執行，也可從 Actions 手動啟動。

部署後先用線上模擬器檢查預覽和傳圖。實機驗證另用支援 Web Bluetooth 的瀏覽器，挑選可覆寫的槽位，再確認面板顯示與預覽一致。

### V2 規劃

| 項目 | 下一步 | 驗證重點 |
| --- | --- | --- |
| 自製硬體 | 依[打樣規劃](hardware/README.md#繁體中文)用開發板接上電子紙，逐步實作[韌體介面](firmware/README.md#繁體中文)。 | 先驗證 BLE 收圖、面板刷新與斷電後讀回圖庫，量測待機及換圖耗電，再決定 PCB 設計。 |
| 模板引擎 | 先試作行事曆與倒數兩種模板，由裝置依時間更新畫面。 | 手機斷線後仍能跨日更新，重啟後能恢復設定，並量測每次更新的耗電。 |
| NFC 碰觸綁定 | 在自製樣機試作手機碰觸後開啟綁定流程，由使用者確認目標裝置。 | 驗證首次綁定、取消、解除及重新綁定，並保留無 NFC 時的 BLE 操作方式。 |

既有 STK01 樣機的 [NFC 測試](docs/03-hardware-reverse.md)未讀到回應。V2 的碰觸綁定規劃僅針對自製樣機，實作範圍與時程仍取決於打樣結果。
