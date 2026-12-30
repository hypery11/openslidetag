# 14 韌體寶藏清單（R30 全字串 + Ghidra 交叉，2026-12-28）

樣本：2,379 函數、2,061 字串。以下為公開文件沒寫、只在韌體裡的功能。

## 1. 工廠測試人格 Test Ble（最有價值）

字串：`Test Ble ADV start/Connected`、`Test Ble device mac/name: EST-EH-T...`、
`AT+MPTEST` / `MPTEST`、`PCBA enter test mode!`、`test screen fac`、`gpio test failed`、
`>>> read/write factory mode flag`、`TEST BLE OK`、`enter test rf fail,fmna or gfp is paired`。

先前在空中看過一次的 `EH-TEST-FF` 即此人格。意涵：工廠以 BLE AT 指令測螢幕/GPIO/RF，
進測試模式有條件（已配對 FMNA/GFP 會被拒）。若能觸發，可能讀到 NFC/料號等工廠資訊；
觸發條件（特定按鍵組合或 BLE 指令）待逆向，是 NFC 死局的另一條路。

## 2. 裝置端行事曆/倒數模板引擎

字串：`Store/Read/Show calendar(countdown) template`、`base template slot`、
`Reto calendar/countdown test start, mode=, interval=60s`、`countdown finished, stop daily refresh`、
`calendar sleep / countdowmn sleep`。

原來行事曆與倒數不是手機每天重傳圖片：手機傳「模板包」進裝置，
裝置自己按時間重畫並定時刷。這解釋了先前倒數實測未跳（我們傳的是一般圖片，
不是模板協議；模板測試字串還自帶 60 秒間隔模式）。

## 3. 其他未公開功能

| 寶藏 | 字串證據 | 意涵 |
|---|---|---|
| 震動模組 | `vibration switch module initialization`、`vib motion detected`、`eh_vib_drv_wakeup_enable` | 除蜂鳴器外有震動回饋/震動喚醒（料待拆機確認）|
| 裝置端每日輪播 | `Image rotate trigger, intervalDays`、`remainingSeconds` | 每日換圖是裝置 RTC 自己做，非 App 推播 |
| SN 查詢 | `SN lookup enable`、`key to sn look up` | 按鍵可觸發序號廣播查詢 |
| 低電量螢幕槽 | `Save raw low-power image slot`、`Reto screen power` | 低電/關機有專屬保留畫面 |
| LED 聲光編排 | `buz and led sync event`、`led color`、`eh_breath_pwm`、`play tone` | 燈效與音效是可編排事件，不只嗶嗶 |
| 第三尋物網 | `cfg_protocol: ... Huijing ...` | 平台還支援慧鯨網路，本機未啟用 |
| Apple UARP | `UARP is enabled` | 除 Nordic 式 DFU 外含 Apple 配件更新協定 |
| FMNA 偵錯點 | `fmna_debug_control_point.c`、`DEBUG is enabled` | Find My 有偵錯控制服務（配對前後行為待查）|
| R2/R3 鎖 | `eh_set_R2_R3_lock`、`fmna_switch_to_r2` | 尋物廣播速率狀態可鎖定 |
| 充電偵測/震動開關/溫控參數 | `eh_chg_det`、`eh_dtsu`、`eh_msa/mxc/sc` | 平台共用周邊（工牌/充電款），本機未必焊 |
| MBR/DFU 細節 | `Update MBR, Addr, CRC`、`APP addr Len CRC` | Bootloader 有 CRC 檢查資訊可供 OTA 分析 |
| 原子化存圖 | `Direct ext flash staged image promotion` | 傳圖先進暫存區再晉升，斷電不壞圖（設計值得抄）|

## 對 OpenSlideTag 的啟發

1. 倒數/行事曆要做「模板進裝置、裝置重畫」才省電，值得列入 V2。
2. Test Ble 的 AT 測試人格是量產必備，V1 就該設計（`tools/` 可先定義指令集）。
3. 存圖原子晉升 + 低電保留畫面是便宜又高感知的小功能，先抄。

## 附錄：完整字串證據索引（2026-12-28 補完）

外洩原始檔名（韌體目錄結構）：
`../fmna/src/{fmna_config_control_point, fmna_connection, fmna_crypto,
fmna_debug_control_point, fmna_motion_detection, fmna_nonowner_control_point,
fmna_state_machine}.c`、`../findmy/fmna/fmna.c`、`protocol.c`、`screen.c`，
EH 驅動：`eh_FM11NT082C.c`(NFC)、`eh_buzzer_std.c`、`eh_led.c`、`eh_gsensor.c`、
`eh_ext_flash_hwspi.c`、`eh_ext_flash_image_store.c`、`eh_dtsu.c`、`eh_cfg_ui.c`、
`eh_url_ndef.c`，以及四家加速度計驅動並存：`eh_msa310.c`、`eh_mxc34x9.c`、
`eh_sc7a20.c`、`eh_stk8321.c`（同一韌體依 BOM 自動認晶片，抄這招可降料件風險）。

分類總數：test/factory 44、power 69、sensor/motion 52、led/buzzer 180、
screen/image 149、radio/finder 142、security/crypto 53（字串分類計數，非功能數）。
