# 12 韌體逆向（OTA 包實拆，2026-12-28）

來源：官方 `GET https://kodakmemorylink.retopro.co/api/firmware/v2/latest`
回傳的 OTA 包，SHA-256 與 API 公告一致。只做靜態字串/結構分析，未刷入任何裝置。

## 樣本

| 欄位 | 值 |
|---|---|
| 檔案 | `captures/apk/EH_QD_XT_T015D004_6_V5.0.0_R30-OTA.zip`（297,209 B）|
| SHA-256 | `0eebac0fc236960f74d940abfe371317cd2dcafb5946da6be21b7e12fd24248e` |
| 內容 | Nordic DFU 格式：`manifest.json` + `firmware.dat`（24 B init）+ `firmware.bin`（448,516 B）|
| 公告版本 | App 顯示 1.0.30；韌體內字串同時有 `..._R30` 與 `..._R10`（R10 應為底層庫版本）|
| 更新說明 | 行事曆/倒數省電、蜂鳴器變柔和、穩定性（官方英文 notes）|

檔名解碼：`EH`(方案/晶片代號) `_QD`(庫 QD_LIB_V2.0.2) `_XT`(平台) `_T015D004`(主板) `_6`(六色) `_V5.0.0_R30`。

## 韌體自曝的架構（字串證實）

| 子系統 | 字串證據 | 意義 |
|---|---|---|
| Apple Find My | `../fmna/src/fmna_*.c`、`fmna_state_machine`、`FMNA Already paired`、`found.apple.com/accessory?pid=` | 完整 FMNA 堆疊在韌體內 |
| Google Find Hub | `GFP init / GFP_v1.0`、`gatt.gfp`、`verify/decrypt google info fail`、`OM_GFP_DEMO` | Google GFP 堆疊同韌體 |
| 雙協定切換 | `cfg_protocol: Apple, Google, Test Ble, Huijing, Custom`、`eh_fmna_gfp_adv_restart`、`tx power index--pair,apple,google,ble` | 一顆晶片多協定，量產燒錄時選協定 |
| NFC | `[fmna_nfc_write_ndef] FM11 Write EEPROM`、`eh_nfc_para_init`、`eh_url_ndef` | FM11 系列 NFC 晶片，支援 NDEF URL |
| 外部 Flash | `eh_ext_flash_hwspi`、`eh_ext_flash_image_store`、`Flash JEDEC ID` | 圖片存外部 SPI Flash（主控內 Flash 不夠或分工）|
| 顯示 | `epd_gpio_init`、`Reto screen power refresh`、`dfu screen start/stop` | EPD 驅動與 DFU 期間的螢幕流程 |
| 感測/周邊 | `eh_gsensor`（加速度計）、`eh_buzzer_std`、`eh_led_*`、`eh_bat_*`（ADC 電量）、`eh_vib_*` | 工牌平台周邊沿用，未必全啟用 |
| DFU | `DFU begin/end/success`、`Header: magic, version, total_size, crc32` | 自有 OTA 標頭 + Nordic DFU 外殼 |

`firmware.bin` 開頭不是 Cortex-M 向量表（前段為 OTA 標頭，版本字串在 offset 1216），
精確晶片型號（EH 代號對應的 SoC）要靠 PCB 絲印或標頭格式比對才能定案，
本文件不猜死。候選仍以型號表的「翌虹提供的 IC」為主線索。

## 安全觀察

- OTA 走 Nordic DFU 的 init packet 機制（有簽章驗證的設計空間），
  是否強制簽章要看 bootloader，光看 App 的 `isDebug()=true`（DFU Service）
  不能下結論。量產自有產品必須啟用簽章 DFU 並關閉 debug。
- 韌體含 `factory reset`、`unpair`、測試 RF 模式字串，出廠測試入口若沒鎖，
  是維修模式風險，列入 11 章待實機查。
- API 以簽名 URL（1 小時效期）發韌體，任何人可呼叫 `latest` 取得，
  這對逆向友善、對原廠也無機密損失（韌體本來就在裝置裡）。

## 對 OpenSlideTag 的直接啟示

1. **雙尋物可以單晶片完成**：原廠證明 FMNA+GFP 同韌體可行，
   但堆疊來自晶片方案商（EH/QD 庫），不是 RETO 自己寫的。
   開源專案要嘛選有雙堆疊授權的方案商，要嘛先做自有尋物（06 章路線 1）。
2. 圖片存外部 Flash 是好設計：主控選型可降一級，圖庫擴充容易。
3. NFC 碰觸綁定體驗值得抄「概念」：碰一下就綁定，比掃描列表好用。

## 主控定案（2026-12-28 追加，韌體向量表證實）

`firmware.bin` 在 offset `0x1000` 有標準 Cortex-M 向量表：
初始 SP `0x200124E0`、Reset/NMI/HardFault 依序為 `0x004040E1/0x00406745/0x00406455`，
且第 14 向量藏有 `0x6626A100`。對照 SEGGER 的 OnMicro OM6x 記憶體地圖
（OPT `0x00400000` 4KB、MBR `0x00401000` 8KB、User `0x00404000` 500KB），
主控定案為 **OnMicro OM6626**：Cortex-M4 @64 MHz、80 KB SRAM、1 MB SFLASH、BLE 5.x、QFN32。
448,516 B 的韌體正好放進 500 KB User 區。先前文件寫的「翌虹提供的 IC」
應理解為方案整合商，晶片本體是 OnMicro；`OM_GFP_DEMO` 即 OnMicro 的 Google 尋物範例。
Thumb 程式碼以 radare2 (`-a arm -b 16`) 在 Reset 入口可正常反組譯，後續可用 Ghidra 載入
（基址 `0x00400000`、檔案 offset `0x1000` 對齊 MBR）做函數級分析，不需拆殼。
