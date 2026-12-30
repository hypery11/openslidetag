# 變更記錄

這裡記錄 OpenSlideTag 使用者與貢獻者需要知道的變更。尚未發版的項目集中在「未發布」，正式發版後再按版本與日期歸檔。

## 未發布（Unreleased）

（尚無）

## v0.2.0 - 2026-12-30

### 變更

- 網頁控制台改版為 E-paper studio：產品級裝置預覽（殼色、背面、輪播模擬）、
  影像/文字/圖案編輯分頁、範例圖、Save PNG，協定與傳輸邏輯拆成 protocol/transport 模組，
  實測向量與 Python 參考實作一致。CI 改為檢查全部 web 模組。

## v0.1.0 - 2026-12-30

### 新增

- [網頁控制台](web/README.md)可在本機產生六色預覽，透過 Web Bluetooth 傳圖、管理槽位、切換輪播、同步時間及響鈴。
- [Python 工具](tools/)提供離線影像轉換、XTE／XTEK 自檢、BLE 掃描、GATT 資訊讀取及實機傳圖。
- [硬體打樣說明](hardware/README.md)、[韌體介面骨架](firmware/README.md)與[實機測試記錄](docs/11-test-plan.md)整理了目前的設計與驗證進度。
- 新增錯誤回報、功能提案、實機驗證表單與 PR 模板，以及[貢獻指南](CONTRIBUTING.md)和[安全通報流程](SECURITY.md)。
- [GitHub Actions](.github/workflows/ci.yml)分別執行 Python 語法檢查、協定自檢與網頁 JavaScript 語法檢查。
- 網頁控制台新增中英雙語切換、拖放/貼上圖片、槽位磚、傳輸預估、批次上傳（多張依槽位遞增）與頁級重試。
- 新增 [GitHub Pages 部署流程](.github/workflows/pages.yml)、[開發路線圖](ROADMAP.md)、[英文 README](README.en.md)與[操作演示 GIF](assets/demo.gif)；網頁可加 PWA manifest 安裝。
- 韌體新增主機可驗證的 C 模組：XTEK 編解碼、圖庫儲存（暫存晉升）、BLE XTE 收包狀態機、Spectra 6 驅動核心、自有尋物廣播與四態主流程，皆與 Python 參考實作或事件序列比對。不宣稱相容 Apple/Google 尋物網路。
- 新增[打樣採購清單](hardware/bom-v1.md)與[發布前審計](docs/18-publish-audit.md)；公開文件中的實機識別碼已遮罩，反編譯衍生檔不隨公開版發布。

### 變更

- [README](README.md) 將網頁操作與離線轉圖分開說明，新增功能表及涵蓋 16 章的文件索引。
