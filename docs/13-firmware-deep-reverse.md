# 13 韌體深入逆向（Ghidra/PyGhidra，2026-12-28）

樣本：`captures/apk/firmware_R30.bin`（448,516 B，官方 OTA R30，雜湊已驗）。
方法：Ghidra 12.1.3 無頭分析（基址 `0x403000`）+ PyGhidra 匯出。
產出在本機 `firmware/ghidra/`（原廠韌體反編譯衍生物，不隨公開版發布）：
`functions.txt`（2,379 函數）、`key_functions.c`（65 個關鍵函數反編譯，5,011 行）、
`string_xrefs.txt`、`firmware_strings.txt`（2,061 條）。
重跑工具：[tools/firmware_analyze.py](../tools/firmware_analyze.py)。

## 映像結構（定案）

| 檔案 offset | 虛擬位址 | 內容 |
|---|---|---|
| 0x0000-0x0FFF | 0x403000-0x403FFF | OTA 前置區（版本字串 `EH_QD...R10` 在 0x4C0、內建圖/參數）|
| 0x1000- | 0x404000- | App 向量表 + 程式碼（User 區 500 KB）|

向量：SP `0x200124E0`、Reset `0x004040E1`、NMI `0x00406745`、HardFault `0x00406455`，
向量[13] `0x6626A100`。主控 **OnMicro OM6626**（見 12 章定案過程）。

## 已確認的韌體行為（字串交叉參照）

| 行為 | 證據函數/字串位址 | 結論 |
|---|---|---|
| DFU 入口 | `FUN_0041a27c`（`DFU begin`）、`FUN_0041a558`（`DFU disabled` 判斷）| DFU 可被狀態旗標關閉（如已配對尋物時），與 App 的「更新前先解除 Find My」提示吻合 |
| 按鍵切圖 | `key change next picture` @00409E76 | 連按切下一張；另有 `Key image switch ignored, current Reto mode...`（行事曆等模式不給切）|
| 蜂鳴器與電量 | `battery read delay due to buzzer playing`、`battery is critically low, set sound volume to low level` | 響鈴時延後量電、低電時自動降低音量 — 原廠 R30 的「柔和一點」是這裡 |
| FMNA | `--- FMNA init ---` @0043559A、`FMNA proto mode`、`fmna_switch_to_r2` | 配對後切慢速廣播（R2）的省電邏輯 |
| GFP | `verify/decrypt google info fail` @0042CA4E/66 | Google 配對資料有驗證+解密，金鑰不在韌體明文區（逐台 provisioning）|
| NFC | `[fmna_nfc_write_ndef] FM11 Write EEPROM` @00435C50 | NFC 寫入含尋物 URL 的 NDEF |
| 帳號金鑰 | `Account Key already saved`、`Account Key List full - erasing LRU` | Find My 帳號金鑰列表存外部/非揮發區，有 LRU 上限 |

## 安全結論（靜態可證範圍）

- 韌體字串中沒有明文私鑰、沒有硬編碼的 Find My/Google 憑證；
  配對資料走「verify + decrypt」，符合 FMNA/GFP 的逐台金鑰設計。
  所以「抓韌體就能複製尋物身分」不成立 — 這是好事，也是開源版必須走認證的原因。
- `firmware.dat`（24 B）不是標準 Nordic DFU protobuf，含 `0x6626` 標記，
  是 OnMicro 自有 OTA init 格式；App 端借 Nordic DFU 函式庫做傳輸外殼。
  是否驗簽要看 MBR（不在此 OTA 映像內），列為未證實，不下結論。
- 韌體含工廠測試字串（`enter test rf fail,fmna or gfp is paired`），
  測試模式在已配對時會拒絕進入，這點設計正確。

## 還能再挖的（不需拆殼、不需實機連線）

1. 以 `key_functions.c` 為起點改函數名，逐個追 XTE 收包（比對立即數 0x58/0x54/0x45）
   與刷屏呼叫鏈，把 App 協定對到韌體 opcode 分派表。
2. 追 `FUN_0041a558` 的 DFU 狀態機，確認哪些狀態下 DFU 被關。
3. 需要時可用 `tools/firmware_analyze.py` 先做快速 triage，再開 Ghidra 專案續作。
