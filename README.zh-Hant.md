# OpenSlideTag

[English](README.md) · **繁體中文**

[![CI 工作流程](https://github.com/hypery11/openslidetag/actions/workflows/ci.yml/badge.svg)](https://github.com/hypery11/openslidetag/actions/workflows/ci.yml)
[![v0.2.0](https://img.shields.io/badge/release-v0.2.0-blue)](CHANGELOG.md#繁體中文)
[![軟體授權 MIT](https://img.shields.io/badge/software-MIT-blue)](LICENSE)

**用瀏覽器把照片傳到你的柯達 KODAK SlideTag（STK01），免裝 App、免註冊。** OpenSlideTag 是獨立開源工具，照片在本機裁切、轉成 240 × 240 六色預覽，再透過 Web Bluetooth 傳到你指定的槽位。

**[開啟照片編輯器](https://hypery11.github.io/openslidetag/?lang=zh)** · [沒有實機？試用模擬裝置](https://hypery11.github.io/openslidetag/?lang=zh&demo=1) · [傳圖教學與連線排錯](https://hypery11.github.io/openslidetag/kodak-slidetag-zh-hant.html)

[![開啟 OpenSlideTag，在模擬電子紙鑰匙圈預覽六色富士山](web/social-preview-zh-hant.png)](https://hypery11.github.io/openslidetag/?lang=zh)

[快速上手](#快速上手) · [功能一覽](#功能一覽) · [文件索引](#文件索引) · [開發路線圖](ROADMAP.md#繁體中文) · [參與開發](CONTRIBUTING.md#繁體中文) · [變更記錄](CHANGELOG.md#繁體中文) · [安全通報](SECURITY.md#繁體中文)

在儲存庫頁首按 **Star** 收藏 OpenSlideTag，下次換照片就能從 GitHub 的星號清單找到工作室。

**目前進度**　STK01 已有[傳圖與輪播實測記錄](docs/11-test-plan.md)。自製的 1.54 吋電子紙鑰匙圈仍在打樣，[韌體模組](firmware/README.md#繁體中文)可在主機測試，尚無可直接燒錄的完整韌體。OpenSlideTag 尚未取得 Apple Find My 或 Google Find Hub 認證。

## 快速上手

### 在瀏覽器預覽與傳圖

1. [開啟工作室](https://hypery11.github.io/openslidetag/?lang=zh)，按「選擇圖片」或拖入照片。預覽會自動更新，可以調整裁切和六色抖色。
2. 要傳到實機，請使用支援 Web Bluetooth 的瀏覽器，例如 Android、macOS 或 Windows 上的 Chrome。先中斷其他 App 的連線，按一下鑰匙圈背面按鈕。
3. 按「連線裝置」→「選擇藍牙裝置」，選取自己的 SlideTag。從 0–11 選一個**可以覆寫的槽位**。空白縮圖也可能對應到已有照片的槽位。
4. 按「上傳到裝置」並確認。保持分頁開啟，資料送完後再等約 30 秒讓電子紙刷新。

沒有實機或正在用 iPhone 的 Safari？[直接試傳到模擬裝置](https://hypery11.github.io/openslidetag/?lang=zh&demo=1)，或下載六色 PNG。模擬器不會請求藍牙權限。

<details>
<summary>查看操作示範與本機啟動方式</summary>

![網頁控制台操作演示](assets/demo.gif)

開發時可用 Node.js 在專案根目錄啟動工作室，無須安裝額外套件。

```sh
npm --prefix web start
```

開啟 [http://localhost:8787](http://localhost:8787)。Web Bluetooth 需要 `localhost` 或 HTTPS。詳見[網頁控制台說明](web/README.md#繁體中文)。使用完畢後按 `Ctrl+C` 停止伺服器。

</details>

### 用 Python 離線轉圖

以下以 Python 3.12 和 macOS／Linux 為例，在專案根目錄執行。先用內附的[四色方格測試圖](assets/test_quadrants_preview.png)驗證環境，之後可將 `--input` 換成自己的照片。

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r tools/requirements.txt
python tools/eink_convert.py --input assets/test_quadrants_preview.png \
  --output frame.bin --preview preview.png
```

開啟 `preview.png` 可檢查 240 × 240 的轉換結果。`frame.bin` 是每像素 4 位元的原始幀，共 28,800 位元組。處理文字或 QR Code 時，可加上 `--no-dither` 關閉抖色。

<details>
<summary>展開協定自檢與 BLE 連線診斷步驟</summary>

協定自檢只用到 Python 標準函式庫。成功時會印出 `xte_protocol self-check OK`。

```sh
python3 tools/xte_protocol.py
```

若要檢查自己的裝置，請先完成上方 Python 安裝步驟並喚醒裝置，再執行掃描。將第二行的 `YOUR_DEVICE_ADDRESS` 換成掃描結果中屬於自己裝置的位址（macOS 使用 CoreBluetooth UUID，Linux 使用 MAC 位址）。

```sh
python tools/ble_scan.py --timeout 15
python tools/ble_dump.py --address YOUR_DEVICE_ADDRESS
```

掃描結果可能包含附近其他裝置的資訊。分享前請先閱讀[資料處理指引](CONTRIBUTING.md#可公開的資料)。

</details>

## 功能一覽

| 想做的事 | 使用方式 | 需要實機 |
| --- | --- | --- |
| 預覽照片、文字卡、色塊與測試圖 | [網頁控制台](web/README.md#繁體中文) | 否 |
| 產生六色 PNG 預覽與原始幀 | [eink_convert.py](tools/eink_convert.py) | 否 |
| 檢查 XTE 指令、分頁與 XTEK 圖檔封裝 | [xte_protocol.py](tools/xte_protocol.py) | 否 |
| 透過 BLE 傳圖至 12 個槽位之一 | [網頁控制台](web/README.md#繁體中文)或 [send_photo.py](tools/send_photo.py) | 是 |
| 顯示或刪除單張圖片、設定輪播、同步時間、響鈴與維持喚醒 | [網頁控制台](web/README.md#繁體中文) | 是 |
| 掃描廣播與讀取 GATT 服務 | [ble_scan.py](tools/ble_scan.py) 與 [ble_dump.py](tools/ble_dump.py) | 是 |

## 文件索引

可從[工作室說明](web/README.md#繁體中文)、[六色範例圖](assets/templates/README.md#繁體中文)、[韌體測試](firmware/README.md#繁體中文)或[硬體規劃](hardware/README.md#繁體中文)開始，再查閱下列技術筆記。

| 主題 | 文件 |
| --- | --- |
| 產品與硬體 | [01 產品全景](docs/01-product-overview.md) · [02 FCC 資料](docs/02-fcc-analysis.md) · [03 硬體分析與拆解](docs/03-hardware-reverse.md) |
| 傳圖與顯示 | [04 BLE 協定與實測](docs/04-ble-protocol-reverse.md) · [05 E Ink Spectra 6 面板](docs/05-eink-spectra6.md) |
| 尋物與 App | [06 Find My／Find Hub](docs/06-findmy-findhub.md) · [07 App 分析](docs/07-app-reverse.md) |
| 自製與驗收 | [08 V1 規格](docs/08-openslidetag-v1-spec.md) · [09 BOM 與打樣](docs/09-bom-manufacturing.md) · [10 法律與智慧財產權](docs/10-legal-ip.md) · [11 測試計畫與結果](docs/11-test-plan.md) |
| 韌體研究 | [12 OTA 韌體分析](docs/12-firmware-analysis.md) · [13 韌體深入分析](docs/13-firmware-deep-reverse.md) · [14 韌體功能線索](docs/14-firmware-treasures.md) |
| 架構與模擬 | [15 FMNA 架構](docs/15-fmna-architecture.md) · [16 Unicorn 模擬進度](docs/16-emulation.md) |

## 參與驗證

仍需要能辨識電路板絲印、面板標籤與電池倉結構的照片，以及待機與換圖電流量測。也歡迎補充未配對、配對中與已配對時的 BLE 行為差異，或提供 FCC 內部照片的公開來源（FCC ID `2BXNB-STK01`）。

請參考[貢獻指南](CONTRIBUTING.md#繁體中文)，用[實機驗證表單](https://github.com/hypery11/openslidetag/issues/new?template=hardware_report.yml)分享已去識別化的結果。涉及安全或隱私的問題請依[安全政策](SECURITY.md#繁體中文)私下通報。

## 與原廠的關係

本專案獨立研究 RETO Production 的 KODAK SlideTag，目標是開發可自行打樣的相容硬體、韌體與工具。請只在自有或獲授權的裝置上操作。自製設計採乾淨室原則，依[協定筆記](docs/04-ble-protocol-reverse.md)與實機觀察自行實作，開發流程未經獨立稽核。我們不散布原廠韌體、App 反編譯碼或商標圖案。官方尋物網路的認證與替代方案見[第 06 章](docs/06-findmy-findhub.md)。

## 授權

- 軟體與工具採用 [MIT](LICENSE)。
- 適用的硬體設計另依 [CERN-OHL-S v2](LICENSE) 提供。
- 文件採用 CC BY-SA 4.0。第三方商標不在授權範圍內。
