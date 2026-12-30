# OpenSlideTag
[English](README.en.md)

[![CI 工作流程](https://img.shields.io/badge/CI-workflow-lightgrey)](.github/workflows/ci.yml)
[![尚未發布](https://img.shields.io/badge/release-unreleased-lightgrey)](CHANGELOG.md)
[![軟體授權 MIT](https://img.shields.io/badge/software-MIT-blue)](LICENSE)

<!-- GitHub 倉庫建立後，把 OWNER/REPO 換成實際路徑，並用下列動態徽章取代上方 CI 占位。
[![CI](https://github.com/OWNER/REPO/actions/workflows/ci.yml/badge.svg)](https://github.com/OWNER/REPO/actions/workflows/ci.yml)
-->

![OpenSlideTag 社群預覽圖](assets/social-preview.png)

![網頁控制台操作演示](assets/demo.gif)

OpenSlideTag 是一套開源的電子紙鑰匙圈工具與硬體設計。你可以在瀏覽器把照片轉成 **240 × 240 六色預覽**，再透過低功耗藍牙（BLE）傳到自己的 KODAK SlideTag（STK01），也可以用 Python 離線轉圖。

[快速上手](#快速上手) · [功能一覽](#功能一覽) · [文件索引](#文件索引) · [參與開發](CONTRIBUTING.md) · [變更記錄](CHANGELOG.md) · [安全通報](SECURITY.md)

**目前進度**　專案已有 STK01 的[傳圖與輪播實測記錄](docs/11-test-plan.md)。自製的 1.54 吋電子紙鑰匙圈仍在打樣階段，[韌體](firmware/README.md)目前只有介面骨架。OpenSlideTag 尚未取得 Apple Find My 或 Google Find Hub 認證。

## 快速上手

以下指令都從專案根目錄執行。網頁與 Python 工具可單獨使用。

### 在瀏覽器預覽與傳圖

準備 Node.js 和 npm，執行下列指令即可啟動控制台。網頁沒有額外套件依賴。

```sh
npm --prefix web start
```

1. 用桌面版 Chrome 或 Edge 開啟 [http://localhost:8787](http://localhost:8787)。按「六色塊」即可試看預覽，這一步不需要藍牙或實機。
2. 換成自己的照片時，選擇圖片檔案後按「轉成六色預覽」。也可以拖曳圖片到預覽框。
3. 要傳圖時，先讓其他 App 斷開連線，按一下裝置背面的按鈕喚醒，再按「連線到 SlideTag」選取自己的裝置。
4. **選擇可以覆寫的槽位**，確認模式後按「上傳到裝置」。等待電子紙刷新，再檢查實際畫面。

Web Bluetooth 需要 `localhost` 或 HTTPS。若無法連線，請先確認瀏覽器支援與藍牙權限，詳見[網頁控制台說明](web/README.md)。使用完畢後，在終端機按 `Ctrl+C` 停止伺服器。

### 用 Python 離線轉圖

以下以 Python 3.12 和 macOS／Linux 為例。先用內附的[四色方格測試圖](assets/test_quadrants_preview.png)驗證環境，之後可將 `--input` 換成自己的照片。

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
| 預覽照片、文字卡、色塊與測試圖 | [網頁控制台](web/README.md) | 否 |
| 產生六色 PNG 預覽與原始幀 | [eink_convert.py](tools/eink_convert.py) | 否 |
| 檢查 XTE 指令、分頁與 XTEK 圖檔封裝 | [xte_protocol.py](tools/xte_protocol.py) | 否 |
| 透過 BLE 傳圖至 12 個槽位之一 | [網頁控制台](web/README.md)或 [send_photo.py](tools/send_photo.py) | 是 |
| 顯示或刪除單張圖片、設定輪播、同步時間、響鈴與維持喚醒 | [網頁控制台](web/README.md) | 是 |
| 掃描廣播與讀取 GATT 服務 | [ble_scan.py](tools/ble_scan.py) 與 [ble_dump.py](tools/ble_dump.py) | 是 |

## 文件索引

| 主題 | 文件 |
| --- | --- |
| 產品與硬體 | [01 產品全景](docs/01-product-overview.md) · [02 FCC 資料](docs/02-fcc-analysis.md) · [03 硬體分析與拆解](docs/03-hardware-reverse.md) |
| 傳圖與顯示 | [04 BLE 協定與實測](docs/04-ble-protocol-reverse.md) · [05 E Ink Spectra 6 面板](docs/05-eink-spectra6.md) |
| 尋物與 App | [06 Find My／Find Hub](docs/06-findmy-findhub.md) · [07 App 分析](docs/07-app-reverse.md) |
| 自製與驗收 | [08 V1 規格](docs/08-openslidetag-v1-spec.md) · [09 BOM 與打樣](docs/09-bom-manufacturing.md) · [10 法律與智慧財產權](docs/10-legal-ip.md) · [11 測試計畫與結果](docs/11-test-plan.md) |
| 韌體研究 | [12 OTA 韌體分析](docs/12-firmware-analysis.md) · [13 韌體深入分析](docs/13-firmware-deep-reverse.md) · [14 韌體功能線索](docs/14-firmware-treasures.md) |
| 架構與模擬 | [15 FMNA 架構](docs/15-fmna-architecture.md) · [16 Unicorn 模擬進度](docs/16-emulation.md) |

開始打樣前，可先看[硬體接線規劃](hardware/README.md)與[韌體模組介面](firmware/README.md)。

## 參與驗證

仍需要能辨識電路板絲印、面板標籤與電池倉結構的照片，以及待機與換圖電流量測。也歡迎補充未配對、配對中與已配對時的 BLE 行為差異，或提供 FCC 內部照片的公開來源（FCC ID `2BXNB-STK01`）。

請參考[貢獻指南](CONTRIBUTING.md)，用「實機驗證」表單分享已去識別化的結果。涉及安全或隱私的問題請依[安全政策](SECURITY.md)私下通報。

## 與原廠的關係

本專案獨立研究 RETO Production 的 KODAK SlideTag，目標是開發可自行打樣的相容硬體、韌體與工具。請只在自有或獲授權的裝置上操作。自製設計採清潔室開發原則，不散布原廠韌體、App 反編譯碼或商標圖案。官方尋物網路的認證與替代方案見[第 06 章](docs/06-findmy-findhub.md)。

## 授權

- 軟體與工具採用 [MIT](LICENSE)。
- 適用的硬體設計另依 [CERN-OHL-S v2](LICENSE) 提供。
- 文件採用 CC BY-SA 4.0。第三方商標不在授權範圍內。
