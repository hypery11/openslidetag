# 04 BLE 協定逆向（APK 實證版，2026-12-28）

> 本章已由 APK 靜態分析證實（jadx 拆 `XTBleProtocol.java` 等），
> 取代先前的假設版。實作見 [tools/xte_protocol.py](../tools/xte_protocol.py)，
> 自我檢查向量與 App 內硬編碼 `58544501070505` 一致。

## GATT（證實）

| 角色 | UUID | 來源 |
|---|---|---|
| XT 圖片服務 | `00002760-08C2-11E1-9073-0E8AC72E1001` | `XTBleProtocol.BLE_SERVICE_UUID` |
| XT Write | `00002760-08C2-11E1-9073-0E8AC72E0001` | 同上 |
| XT Notify | `00002760-08C2-11E1-9073-0E8AC72E0002` | 同上（Read 回空字串，無 Read 特徵）|
| Reto 管理服務 | `0000FFE0` / Read+Notify `FFE1` / Write `FFE2` | Bridge `getBleUuids()` 回 JS 層 |
| 裝置名稱特徵 | `276008c2-11e1-9073-0e8a-c72e00022a00` | Bridge 掃描 log（XT 底 + 0x2A00）|

## 廣播解析（證實）

XT 廣播 Manufacturer Data 開頭需通過 `isValidAdvertisementHeader`：
byte0=`0x58('X')`、byte1=`0x52/0x54`、byte2=`0xFC/0xFD/0xFE/0x04`。
解析欄位（`getDeviceBleInfoFromCBAdvDataManufacturerData`）：

| Offset | 欄位 |
|---|---|
| 3 | hardwareVersion（hex）|
| 4-5 | softwareVersion（高 nibble.低 nibble. byte5）|
| 6-7 | deviceNumber（BE16，SlideTag=166）|
| 8 | battery % |
| 9 | 高 nibble=chipType、低 nibble=sendPower |
| 末 6 B | MAC（過濾全 0/全 F）|

本機初掃（2026-12-28）沒掃到 SlideTag 的原因更清楚了：它廣播的是
XT 廠商資料格式，不是帶名字的可連線廣播給人看的；要用上面的 header 過濾。
`tools/ble_scan.py` 已印出 manufacturer_data，照 offset 解即可認出 166 號。

## 指令幀 XTE Command（證實）

```
offset 0-2 "XTE" | 3 ver=0x01 | 4 total_len | 5 checksum=sum(bytes[6:])&0xFF | 6 opcode | 7.. params
```

Opcode 表（`XTBleProtocol` + `BLEControlJni.Reto*` 枚舉）：

| Opcode | 名稱 | 參數 |
|---|---|---|
| 0x01 | delete-flash | u32be 長度，或 3×u32be(+index) |
| 0x02 | fix-data-order | 無 |
| 0x04 | brush/update | 首 byte 子型（0/3/4）+ 圖索引 |
| 0x05 | hw-update-start | 無（硬編碼向量 `58544501070505`）|
| 0x07 | time-sync | u32be Unix 時間（Reto TIME_SYNC_07）|
| 0x0E | namecard-clear | [04] |
| 0x13 | pic-refresh | 無 |
| 0x18 | config-key | 子型 + 資料 |
| 0x19 | verify-signature | 資料列表 |
| 0x1A | find-ring（聲光尋物）| 次數 |
| 0x1B | image-confirm | mode, action, index, ?, u32be×2 時間（Reto IMAGE_CONFIRM_1B）|
| 0x1C | image-switch-mode | 0=順序 1=隨機（IMAGE_SWITCH_MODE_1C）|
| 0x20 | restart | u16be 延遲秒 |

Reto 模式：mode 1=App 顯示、2=相簿、3=幻燈片、4=行事曆、5=倒數；
action 0=僅顯示、1=存+顯示、2=僅存、3=刪一、4=刪全部、5=刪全部不顯示。

## 資料幀 XTE Page + XTEK 檔（證實）

Page：`"XTE" ver=0x02, len BE16, checksum, total_pages, page_index, payload≤1211B`，
最多 255 頁，再依 MTU 切小包（`buildBleMtuPackets`）。

XTEK 單圖：`"XTEK" + u32be(sum bytes[12:]) + u32be(total) + type=1 + u32be(17)`
+ 圖標頭（8×0x00 + u32be寬 + u32be高 + compress旗標 + u32be body長）+ body。
Body 是 `packSixColor`：4bpp、每列補到 4 像素倍數；240×240 未壓縮 28,800 B。
壓縮是 RLE-half：前/後半各跑 `(count,value)`，count 上限 255。
六色索引：**0黑 1白 2黃 3紅 5藍 6綠**（4 保留），由純色對照函數證實。

回應解析 `getBleSendResult/parseBleData`：裝置回 XTE ver=0x04 幀，
byte6 為原 opcode，0xFF 表示失敗，其餘依 opcode 解（0x13/0x18 等有位元圖回報）。
Token（Find My 配對字串）走 XTEK type=3 的 `"T"+len+sum+內容` 封裝，
再用同一 Page 通道送（`getFindMyTokenSendPageData`）— 這是 App 側把
尋物 token 交給裝置的路徑，token 內容本身仍受 FMNA/GFP 加密保護。

## 與先前假設的差異（修正紀錄）

- 先前假設「私有圖片服務 + 標準 Battery 0x180F」是錯的：實際是 XT 2760 服務
  + FFE0 管理服務，電量在廣播 byte8，不必連線讀。
- 幀大小先前算 28,800 B 正確，但實際傳輸還包 XTEK 標頭 + Page 分頁 + 可選 RLE，
  純白圖可壓到數百 bytes（工具實測 266 B / 1 頁）。

## 實機互動驗證（2026-12-28，重置後，已連線實測）

| 項目 | 實測值 |
|---|---|
| XT 廣播 | Company ID `0x5258`（"XR"），值 `FD03101C00A6 58 060101FFFF [6 bytes redacted]` → 型號 166、電量 88%、SW 1.0.28 |
| XT GATT | 服務 `2760...1001`、Write `...0001`（write-without-response）、Notify `...0002`、名稱字元 `...2A00` = `"MS01"`（平台預設名，App 另以型錄名顯示）|
| time-sync 0x07 | 回 `58544504080607FF`（FF 回應碼，待解讀）|
| pic-refresh 0x13 | 5 秒內無通知（電子紙全刷約 30 秒）|
| find-ring 0x1A | 回 `585445040CCA1AFF A1CC44 0000000000` — 內含型號鍵 A1CC44 |
| Google 人格 | 名 `Kodak SlideTag Photo Tracker`，FE2C 服務資料同為 `A1CC44`，DIS：`OM_GFP_DEMO` / Ehong Technology / GFP_v1.0 |
| 身分結論 | XT（MS01 名）與 Google（Kodak 名）回同一型號鍵，**同一台 SlideTag 的不同人格**，非兩台裝置 |

## 刷圖廣播觸發條件（2026-12-28 韌體追蹤 + 實測）

- 韌體 `FUN_00429b04` 列印 `custom ble adv start, paired(%d)`：XT（custom BLE）廣播由
  電源狀態機 `FUN_00426b48` 在初始化/狀態切換時啟動，受 FMNA/GFP 配對旗標 gate。
- 實測：開機後或重置後 XT 窗口容易出現；設定完成（存圖+時間同步）後，按鍵只觸發
  尋物人格藍燈（約 30 秒），連續掃描 600 秒亦無 XT。原廠流程字串亦顯示按鍵用途是
  「從關機開機」準備刷圖，非已開機時再按。
- 可靠測試作法：電源重置（拔電池）開窗 -> 連續掃描立刻連入 -> keep_awake 持連不放。

## FFE0 調查結論（2026-12-28，韌體+APK 雙向深挖）

- 韌體 R30：無 FFE0/FFE1/FFE2 服務（128-bit 不存在、FFE2 位元組僅 3 處雜訊、
  無 FFE ASCII）。實際服務只有 DIS 180A、GFP FE2C(+1519)、FMNA FD44、XT 2760。
- APK：FFE 三件組只出現在 Bridge 的 `getBleUuids()`（回 JS 的描述表），
  JS 層無任何呼叫點（Hermes 全文僅模組規格+包裝函數）。判定為 XT 通用 SDK
  遺留/其他機型（N32 平台）用的描述，SlideTag（166/OM6626）不使用。
- PresenceLink（App 的常駐連線）走的是 Reto/XT GATT（2760），不是 FFE。

### FFE0 的標準出處（網路文件，2026-12-28 查證）

- FFE0/FFE1/FFE2 是華茂 HM-10 家族開創、後成事實標準的「BLE UART 透傳」佈局：
  DX-BT04/DX-BT18、JDY-18 等模組規格書皆寫 Service FFE0、Notify FFE1、Write FFE2，
  用途是手機與 UART 串口互傳原始位元組（20 B/包），與 getBleUuids 回傳的三件組逐項吻合。
- 翌虹官網證實其與星泰（XT）策略合作六色電子紙，EH-MD156 為 1.54" 六色 BLE 5.4
  尋物顯示模組（與 SlideTag 同品類）；本機韌體主控實測為 OnMicro OM6626。
- 因此 FFE 描述在 Memory Link 中屬 XT 通用 SDK 的串口裝置支援/遺留介面，本機未實作。
