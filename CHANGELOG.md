# Changelog

[繁體中文](#繁體中文) · [OpenSlideTag](README.md)

Changes for OpenSlideTag users and contributors are grouped by release date. Work on the default branch appears under Unreleased until the next release.

## Unreleased

- GitHub now opens in English. The [Traditional Chinese README](README.zh-Hant.md) remains one click away. The [previous English URL](README.en.md) still leads to the editor, simulator and full documentation.
- The [studio](web/README.md) and both photo guides now have a **Star on GitHub** link with the GitHub logo. It opens the repository in a new tab. The star animates when the studio opens and can replay as you change photos, save a PNG or finish a transfer. The animation respects reduced motion preferences.
- The contribution guide, security policy, issue forms and pull request template now lead with English and include Traditional Chinese.

## v0.2.0 - 2026-12-30

### Changed

- The e-paper studio gained a casing and back view, a simulated slideshow, separate image, text and pattern tools, samples and PNG export.
- The protocol and transfer code moved into separate modules. Test vectors matched the Python reference. CI now checks all browser JavaScript modules.

## v0.1.0 - 2026-12-30

### Added

- The [web console](web/README.md) can preview six colors locally, transfer photos over Web Bluetooth, manage slots and slideshows, sync the clock and ring a tag.
- [Python tools](tools/) support offline image conversion, XTE and XTEK checks, BLE scans, GATT inspection and image transfers.
- [Hardware notes](hardware/README.md), [firmware interfaces](firmware/README.md) and [device test results](docs/11-test-plan.md) document the prototype.
- New bug, feature and hardware forms, a pull request template, [contribution instructions](CONTRIBUTING.md) and a [security policy](SECURITY.md) help contributors get started. [GitHub Actions](.github/workflows/ci.yml) checks Python, JavaScript and the protocol implementation.
- The web console gained English and Traditional Chinese, drag and drop, clipboard import, slot tiles, transfer estimates, consecutive batch transfers and page retries.
- Added a [GitHub Pages workflow](.github/workflows/pages.yml), a [roadmap](ROADMAP.md), an [English README](README.en.md), a [demo](assets/demo.gif) and a web app manifest.
- Host tests cover the C image codec, staged gallery writes, BLE parser, display driver, independent finder and application state machine. The finder has no integration with Apple Find My or Google Find Hub.
- Added a [prototype parts list](hardware/bom-v1.md) and [publication audit](docs/18-publish-audit.md). Device identifiers were redacted and decompiler output was excluded from the public release.

### Changed

- The [README](README.md) separates browser and offline workflows, lists available features and links to 16 engineering chapters.

## 繁體中文

[English](#changelog) · [專案首頁](README.zh-Hant.md)

這裡記錄 OpenSlideTag 使用者與貢獻者需要知道的變更。尚未發版的項目集中在「未發布」，正式發版後再按版本與日期歸檔。

### 未發布（Unreleased）

- GitHub 首頁改為英文優先，頁首可切換至[完整繁中版](README.zh-Hant.md)。[原英文網址](README.en.md)保留工作室、模擬器及完整說明的入口。
- [工作室](web/README.md#繁體中文)與中英傳圖教學新增「在 GitHub 收藏」連結，附 GitHub 標誌。另開專案分頁後按 Star 即可收藏。開啟工作室、切換照片、儲存 PNG 或完成傳圖時都能觸發星星動畫，並遵循「減少動態效果」偏好。
- 貢獻指南、安全政策、Issue 表單與 PR 模板改為英文優先，保留繁中說明。

### v0.2.0 - 2026-12-30

#### 變更

- 網頁控制台改版為 E-paper studio：產品級裝置預覽（殼色、背面、輪播模擬）、
  影像/文字/圖案編輯分頁、範例圖、Save PNG，協定與傳輸邏輯拆成 protocol/transport 模組，
  實測向量與 Python 參考實作一致。CI 改為檢查全部 web 模組。

### v0.1.0 - 2026-12-30

#### 新增

- [網頁控制台](web/README.md#繁體中文)可在本機產生六色預覽，透過 Web Bluetooth 傳圖、管理槽位、切換輪播、同步時間及響鈴。
- [Python 工具](tools/)提供離線影像轉換、XTE／XTEK 自檢、BLE 掃描、GATT 資訊讀取及實機傳圖。
- [硬體打樣說明](hardware/README.md#繁體中文)、[韌體介面骨架](firmware/README.md#繁體中文)與[實機測試記錄](docs/11-test-plan.md)整理了目前的設計與驗證進度。
- 新增錯誤回報、功能提案、實機驗證表單與 PR 模板，以及[貢獻指南](CONTRIBUTING.md#繁體中文)和[安全通報流程](SECURITY.md#繁體中文)。
- [GitHub Actions](.github/workflows/ci.yml)分別執行 Python 語法檢查、協定自檢與網頁 JavaScript 語法檢查。
- 網頁控制台新增中英雙語切換、拖放/貼上圖片、槽位磚、傳輸預估、批次上傳（多張依槽位遞增）與頁級重試。
- 新增 [GitHub Pages 部署流程](.github/workflows/pages.yml)、[開發路線圖](ROADMAP.md#繁體中文)、[英文 README](README.en.md)與[操作演示 GIF](assets/demo.gif)；網頁可加 PWA manifest 安裝。
- 韌體新增主機可驗證的 C 模組：XTEK 編解碼、圖庫儲存（暫存晉升）、BLE XTE 收包狀態機、Spectra 6 驅動核心、自有尋物廣播與四態主流程，皆與 Python 參考實作或事件序列比對。不宣稱相容 Apple/Google 尋物網路。
- 新增[打樣採購清單](hardware/bom-v1.md)與[發布前審計](docs/18-publish-audit.md)；公開文件中的實機識別碼已遮罩，反編譯衍生檔不隨公開版發布。

#### 變更

- [README](README.zh-Hant.md) 將網頁操作與離線轉圖分開說明，新增功能表及涵蓋 16 章的文件索引。
