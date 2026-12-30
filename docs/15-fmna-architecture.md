# 15 FMNA 架構圖（由外洩原始檔名還原，2026-12-28）

韌體字串洩漏了 OnMicro/EH 的 FMNA（Apple Find My）原始碼目錄。
這是理解整台尋物行為最快的地圖，比逐函數猜快得多。

## 原始碼樹（字串證實）

```
../findmy/fmna/fmna.c                 總進入點
../fmna/src/fmna_state_machine.c      狀態機（見下）
../fmna/src/fmna_connection.c         BLE 連線/廣播切換
../fmna/src/fmna_config_control_point.c   GATT 配置控制點（原廠設定入口）
../fmna/src/fmna_debug_control_point.c    GATT 偵錯控制點（DEBUG is enabled）
../fmna/src/fmna_nonowner_control_point.c 非擁有者控制點（拾獲者流程）
../fmna/src/fmna_motion_detection.c   移動偵測（防跟蹤提醒）
../fmna/src/fmna_crypto.c             金鑰滚动/帳號金鑰（ServerSharedSecret）
eh_fmna_gfp_adv_restart / eh_set_R2_R3_lock / eh_R2_R3_reset   EH 整合層
```

## 狀態機（字串還原）

| 狀態/事件 | 字串證據 |
|---|---|
| 未配對/配對中 | `FP_STATE_FMDN_UNPAIRED`、`Starting PAIRING ADV`、`PairingSession` |
| 附近/分離 | `Starting NEARBY ADV`、`Starting SEPARATED ADV`、`FP_STATE_FMDN_SEPARATED`、`sound start - separated` |
| R2/R3 速率 | `R2-only phone detected, switch immediately`、`R3 pairing fail count`、`rebooting into R2 mode`、`eh_set_R2_R3_lock 0/1` |
| 擁有者連線 | `Set FMN owner connected` |
| 解除配對 | `eh_unpair_end_timer_callback`、`pair info cleared` |

判讀：EH 把 Apple 的 R2（慢速附近）/R3（快速配對）做成可鎖定模式，
手機只支援其中一種時會強制切換並重開機進該模式。這解釋了重置後
廣播行為會階段性改變，不是裝置壞掉。

## 三個控制點的意義（逆向入口排序）

1. **Config Control Point**：原廠寫入產品資料/金鑰的入口（Product Data 字串在旁），
   工廠模式與 provisioning 很可能經它，是下一步追工廠觸發的主線。
2. **Debug Control Point**：`DEBUG is %senabled` 顯示可開關，若未配對可達，
   可能讀到狀態/版本；不得用於繞過擁有者保護，僅記錄存在。
3. **Nonowner Control Point**：拾獲者取得序號/協助歸還的標準流程。

## 與工廠模式的關係（同步進行中）

開機流程 `FUN_004274e8`：EH_BOOT_CONFIG → 協定選擇（NV 0x79 位元：
Apple/Google/TestBle/Huijing/Custom，無設定預設 Test Ble）→ PP 初始化 →
工廠旗標（NV 0xF2，bit7）。已找到旗標的清除路徑（FMNA 清理時 `FUN_004301e2(0)`），
設定路徑疑在 Config Control Point 的 provisioning 指令裡，追蹤中。

## 隱私邊界

本文件只畫架構，不提供繞過 Find My 擁有者鎖、金鑰擷取或冒充配對的方法。
帳號金鑰在韌體內的儲存/滚动細節亦不展開（見 12 章安全結論）。

## 工廠模式觸發結論（2026-12-28 追完）

呼叫鏈：開機 `FUN_004274e8` → `FUN_0042c964` 讀 NV 0x79 協定位元
（Apple/Google/TestBle/Huijing/Custom；讀不到或 0 時預設 TestBle 並印
`No Protocol, Test Ble start!`）→ PP 初始化 → `FUN_004301d8` 讀工廠旗標 NV 0xF2。

- 清除路徑已定位：FMNA 清理函數 `FUN_0040b9c8` 呼叫 `FUN_004301e2(0)` 清 bit7，
  寫入器為 `FUN_00430154`（NV 0xF2）。
- 設定路徑（bit7=1）在 R30 App 映像中**沒有直接呼叫者**（Ghidra 全引用僅清除端，
  二進位亦無函數指標表項）。判定：工廠旗標與協定設定是在 PCBA 階段由治具
  （SWD/UART）寫入 NV，不經零售 BLE；零售機的完整重置清配對但不清協定 provisioning，
  故 Test Ble 不再出現。先前重置後看過一次 EH-TEST，應為未配對時測試射頻的短暫窗口
  （字串：`Err! enter test rf fail,fmna or gfp is paired`，已配對即拒）。
- Config Control Point 的配置結構已定位（FMNA init `FUN_0043557c` 列印）：
  +0x00 ADV index、+0x01 DEBUG、+0x02 UARP、+0x04 FW max size、+0x95 Product Data(8B起)、
  +0xB0 is_for_auth、+0xB2 proto mode。此結構由 PP/Flash 載入，非零售 BLE 可寫。

下一步（實證）：在未配對+剛開機窗口獵 EH-TEST 廣播，連入後試 AT 指令集
（AT+MPTEST 等），驗證是否為 Test Ble 服務；若需 provisioning 才能進，
則工廠模式對零售機結案為「治具限定」。

## Test Ble 實連突破（2026-12-28）

EH-TEST-FF 連入成功：服務 `0000FA00` + 特徵 `0000FA01`（write/notify/read）為 AT 通道，
另有 Nordic DFU `0000FE59`。實測：`AT+MPTEST` -> `OK`，`AT+VERSION?` -> `invalid cmd / ERR`。
窗口在未配對+剛開機時出現，連線/逾時後關閉；keep_awake 佔線會壓住它，重獵前須先放線。

## Test Ble AT 實測（2026-12-28，FA01 通道）

已驗證回應：
- `AT+MPTEST` -> `OK`（進入/確認測試模式）
- `AT+MAC` -> `MAC: <REDACTED>`（完整位址已遮罩，與 GFP System ID 對應）
- `AT+BAT` -> `BatVoltage: 2.947` + `OK`
- `AT+VERSION` / `AT+INFO` -> `invalid cmd / ERR`
- `AT+SCREEN/LED/KEY/NFC/SN/HELP` -> 無回應（不存在或靜默動作，待鏡頭旁證）

韌體另有第二組 OnMicro TXE AT 解析：`AT+UV`(版本字串 TXE=AT+UV)、
`AT+UBAT=`(0~100)、`AT+URXE=`、`AT+UTXE=`，待下一窗口實測。
完整紀錄：captures/ble/full_hunt.log。

## AT 第二輪（TXE/動作類）

- `AT+UV/UBAT/URXE/UTXE/VER/FW/TEST/MODE` 在 FA01 皆回 `invalid cmd`：
  TXE 解析器不在 Test Ble 通道（應屬晶片 UART 服務）。
- `AT+SCREEN/DISP/EPD/LED/LIGHT/BUZZER` 無回應，連線隨後在 BEEP 處斷開
  （疑似測試會話逾時/命令數上限）。動作效果因鏡頭角度已移位，未能旁證。

## AT 收尾輪（2026-12-28，免鏡頭依使用者指示）

- `AT+LED` -> `ERR=1, invalid parameters`：LED 指令存在但需參數
  （韌體另有 `led_ms invalid parameters`，疑為 LED 編號+毫秒格式，待下輪確認參數）。
- `AT+NAME` -> `NAME: <7 bytes binary>` + `OK`：回非 ASCII 原始位元組（疑似未初始化/指標字串，工廠版小瑕疵）。
- 其餘 `AT+LED?/LIGHT/BUZZER/BEEP/SOUND/NAME?/UART/BLE/ADV/TEMP/VOLT/RTC/TIME`
  皆 `invalid cmd / ERR`。鏡頭當時照 Mac 螢幕，動作效果未旁證（使用者指示免鏡頭）。
- 已知有效 AT 全表目前：MPTEST、MAC、BAT、LED（需參數）、NAME。

## AT+LED 參數定案（2026-12-28）

格式 `AT+LED=<編號>,<毫秒>` 有效（編號 0/1/2/3/255 與 100-3000ms 皆回 OK）；
`AT+LED=0` 單參亦可（疑關閉）。`AT+LED=1`、`AT+LED=100/1000` 單參及空白分隔
皆回 `ERR=1, led_ms invalid parameters`。工廠 AT 有效表最終版：
MPTEST、MAC、BAT、NAME、LED=<n>,<ms>。

## 工廠測試選單全表（韌體字串 0x66107 起，2026-12-28）

Token（AT+<token> 形式，MAC/BAT/LED 已實證）：
SCREENFAC（test screen fac）、MAC、LED、EXTFID（read flash id）、WID、ZD（read zd status）、
NAME（set device name）、RF（start/stop singletone，勿亂發射）、BI、SL（enter to sleep）、
TM、SCREEN（test screen）、SN（read sn）、SHUTDOWN（勿送）、LIB_INFO（read lib version）、
IO（test IO）、WP、DR（Deep reset，勿送）、FR（Factory reset，勿送）、VR（read version?）、
GS（read gsensor id and status）、RT（read token and checksum）、MPTEST、BU、BZ（play sound）、
另有 update Board Data / query Board Data Info（Modelid/AccessoryCategory/ProductData/
GModelName/GManufacturerName）與 test ext flash / test mask。
危險指令（SHUTDOWN/DR/FR/RF/寫 Board Data）列管不送。

## 工廠選單實測第一批（2026-12-28）

| 指令 | 回應 |
|---|---|
| AT+SCREENFAC | invalid cmd |
| AT+EXTFID | OK（無附加數據）|
| AT+GS | `GSensorName: MSA310` / `GSensorID: 0x13` / OK |
| AT+SN | `SN: <REDACTED>` / OK |
| AT+LIB_INFO | `EhLibVersion: QD_LIB_V2.0.2` / OK |
| AT+RT / BI / TM / WP | 無回應 |
| AT+ZD | 連線中斷（會話結束）|

未及測：SCREEN、VR、BZ、BU、IO、WID（下窗口補）。
三軸定案 MSA310；序號格式與 JS 字串描述一致（完整序號已遮罩）。

## 工廠選單補測嘗試（at_menu2，2026-12-28）

補測腳本以連續回呼掃描 `EH-TEST*` 廣播 600 秒，目標指令為
`AT+SCREEN`、`AT+VR`、`AT+BZ`、`AT+BU`、`AT+IO`、`AT+WID`、`AT+ZD`。
本輪結果：`EH-TEST not found`，未建立 FA01 連線，因此上述指令皆未送出，
不能判為有效、無效或無回應；狀態仍是「未測得窗口」。

先前第一批已出現 `AT+ZD` 連線中斷，但本輪沒有重現或排除它，
所以 `AT+ZD` 維持「曾使會話結束、語義未定」，不列入已驗證功能。

## 工廠選單補測成功（2026-12-28，第二次 at_menu2）

使用者再次按鈕後，本輪即時掃到 `EH-TEST` 並連入 FA01；
`AT+MPTEST` 先回 `OK`，確認 AT 通道有效。接著依序送出：

| 指令 | 本輪結果 |
|---|---|
| AT+SCREEN | 無回應（1.6 秒內無通知） |
| AT+VR | 無回應 |
| AT+BZ | 無回應 |
| AT+BU | 無回應 |
| AT+IO | 無回應 |
| AT+WID | 無回應 |
| AT+ZD | 無回應，且本輪未斷線 |

判讀：這七個 token 與 `AT+VERSION` 類不同，沒有回 `invalid cmd / ERR`，
但也不能只憑無回應認定功能已執行。`SCREEN`、`BZ`、`BU`、`IO` 可能屬
靜默動作或需更長執行時間；`VR`、`WID`、`ZD` 若是讀取類，預期應回數據，
本輪未回，因此先列為「已送達、無回應、語義未定」。

`AT+ZD` 本輪沒有重現第一批的連線中斷，代表先前斷線可能與會話逾時、
命令順序或當時狀態有關，不能單獨歸因給 ZD。

## 工廠選單補測第三輪確認（2026-12-28）

使用者再次開窗後，本輪再次連入同一 `EH-TEST` 的 FA01 通道；
`AT+MPTEST` 回 `OK`。`AT+SCREEN`、`AT+VR`、`AT+BZ`、`AT+BU`、
`AT+IO`、`AT+WID`、`AT+ZD` 再次全部無回應，且連線未中斷。

這使判讀更穩：這七個 token 在目前零售機 Test Ble 會話中可送達，
但不產生 AT 回覆。它們不列入「已驗證有效功能」；若要確認
`SCREEN/BZ/BU/IO` 是否有靜默實體效果，需要同步觀察螢幕、聲音或 IO 狀態。
原始紀錄：`captures/ble/at_menu2_round3.log`。

## 同步旁證輪（at_effects，2026-12-28）

時間軸（相對掃描開始）：10.0s 連入 EH-TEST，11.8s `AT+MPTEST` 回 `OK`，
13.8s 送 `AT+SCREEN`、19.8s 送 `AT+BZ`、25.8s 送 `AT+BU`、31.8s 送 `AT+IO`，
四者各等 6 秒皆無 AT 回覆，42.2s 正常結束。

AT 側結論不變：四個動作類 token 均無回覆。是否曾出現螢幕變化或聲音，
需以使用者同步觀察對照上述時間點後才能升級判讀；未對照前不列為實體效果已證實。
原始紀錄：`captures/ble/at_effects.log`。

第二輪同步旁證（at_effects2）結果相同：25.0s 連入、27.0s `MPTEST` 回 `OK`，
29.0s `SCREEN`、35.0s `BZ`、41.0s `BU`、47.0s `IO` 各等 6 秒仍無 AT 回覆，
54.7s 正常結束。原始紀錄：`captures/ble/at_effects2.log`。
