# 11 測試計畫與完成定義

## 逆向驗證（原廠實機）

| # | 項目 | 方法 | 狀態 |
|---|---|---|---|
| R1 | FCC Internal Photos 判讀絲印 | 瀏覽器手動下載 PDF | 待你放檔 |
| R2 | 拆機 PCB 照/抄板表 | 03 章 SOP | 待實機 |
| R3 | BLE 三狀態廣播/GATT | `tools/ble_scan.py`、`ble_dump.py` | 本機初掃未見裝置（2026-12-28）|
| R4 | 換圖封包 | HCI/PacketLogger/nRF Sniffer | 待抓 |
| R5 | 面板型號 | 面板標籤照 | 待實機 |
| R6 | 續航/電流 | 電流量測 | 待實機 |

## V1 樣機驗證

| # | 項目 | 通過標準 |
|---|---|---|
| V1 | 換圖 12 張 | 10 台全過，斷線可重傳不壞圖 |
| V2 | 切圖/輪播 | 雙擊切圖、每日輪播、皆可靜音 |
| V3 | 尋物 | 自有 App 可響鈴/停鈴，距離記錄 |
| V4 | 電源 | 待機/換圖耗電換算續航 ≥ 6 個月典型 |
| V5 | 工具 | 轉換預覽與實機顯示一致，QR 可掃 |
| V6 | 機構 | 跌落 1 m×6 面不斷殼、電池蓋可換電 |
| V7 | 認證預掃 | 輻射預測無明顯超標 |

## 已知未驗證（誠實清單）

- 原廠主控型號、GATT UUID、換圖封包格式、DFU 方式 — 全部待 R1-R4。
- 本文件的所有成本/續航數字是估算或目標，不是實測結果。
- Find My/Find Hub 官方認證未申請，V1 僅自有 BLE 尋物。

## 實機閉環驗證（2026-12-28 追加，全數通過）

| # | 項目 | 結果 |
|---|---|---|
| L1 | 重置後廣播捕獲 | Kodak（FE2C/A1CC44）+ XT（0x5258/型號166/電量88%）+ FD44 三人格 |
| L2 | GATT dump | XT 2760 服務、Google FE2C、DIS（OM_GFP_DEMO/Ehong）皆取得 |
| L3 | 自建指令 | time-sync、find-ring（裝置嗶一聲，使用者確認）、image-confirm 皆獲回應 |
| L4 | 回應碼 | 對照原廠解析器：byte7=`0xFF` 為成功 |
| L5 | 自寫傳圖 | 四格測試圖（紅黃藍綠+黑框）成功顯示於實機（使用者確認）|
| L6 | 正式工具 | `tools/send_photo.py`（任意照片免原廠 App 傳圖）|

## 全功能測試結果（2026-12-28，tools/test_all.py + 鏡頭驗證）

| 項目 | 結果 | 證據 |
|---|---|---|
| GATT 清單 / FFE0 | XT 服務在，FFE0 此狀態不出現 | test_baseline 前 log |
| 名牌圖（槽2）| 通過，文字可讀 | test_namecard.jpg：OST TEST/Name/Tel/Mail（範例值）|
| QR（槽3）| 通過，鏡頭幀可解碼 | OpenCV 解出 https://example.com/openslidetag-qr-test |
| 切換模式 0x1C | 指令回應成功（回應對齊有 1B 殘留，列觀察）| test_all_results.json |
| 幻燈片輪播（槽4/5）| 通過，45 秒內畫面自動換 | slideshow_a（刷洗中淡黃）-> slideshow_b（藍橫紋）|
| 倒數（槽6, +90s）| 未觀察到自動切換 | countdown 前後皆藍橫紋：裝置維持幻燈片模式，倒數應由 App 端重產生 |
| 刪單張（槽2）+ 顯示已刪槽 | 指令成功；已刪槽回應 0x68（狀態碼）| display resp 5854450408831B68 |
| 刪後槽位重用 | 通過 | test_restored.jpg：OST TEST / Restored OK |
