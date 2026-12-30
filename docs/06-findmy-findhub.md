# 06 Find My / Find Hub 雙尋物：門檻與開源路線

## 原廠做法（A 級事實）

SlideTag 同時支援 Apple Find My 與 Google Find Hub，一台裝置在 iPhone
或 Android 上都能加入尋物網路。這不是寫個 BLE 廣播就能做到的：
兩邊都要廠商認證、專屬韌體協定與金鑰provisioning。

| 項目 | Apple Find My | Google Find Hub |
|---|---|---|
| 計畫 | MFi Program + Find My Network 配件計畫 | Find Hub 配件計畫（原 Find My Device）|
| 文件 | NDA 下發放的 FMNA 規格 | NDA/合作夥伴文件 |
| 量產 | 需 Product Plan / PPID、Apple 審核 | 需 Google 審核與認證 |
| 韌體 | FMNA 協定堆疊 + 金鑰 | Find Hub 協定堆疊 + 金鑰 |
| 隱私模型 | 旋轉公鑰廣播、端到端加密回報 | 同類旋轉識別設計 |

公開技術線索（Nordic 論壇/文件）：單網路最低可用 nRF52832 512 KB，
雙網路無外掛 Flash 最低 nRF52840 等級；Apple 側對發射功率有約 +8 dBm
等級的要求推定。這與 03 章的主控推定一致。

## 開源專案的現實（三條路，先講清楚）

| 路線 | 能否出貨 | 說明 |
|---|---|---|
| 1. 自有 BLE 尋物（開源）| 可 | 自己 App/自架回報，只在自有使用者間回報位置。隱私與覆蓋率自己負責。**V1 預設走這條。** |
| 2. 申請 MFi + Google 認證 | 可，但要公司與時間 | 以你公司名義申請、送審、付費，韌體用官方堆疊。文件保密，不能把官方堆疊開源。 |
| 3. 買已認證模組/方案商 | 可，最快 | 用通過雙認證的模組/IDH 方案，整機再送審。成本高、彈性低。 |

**不能做的事**：把逆向出的 FMNA 私有協定/金鑰流程寫成開源碼散布、
仿冒原廠的身分去加入 Find My、或宣稱「相容 Find My」卻未認證。
這不只是法律問題，Apple/Google 會在網路側擋未認證配件。

## V1 韌體的尋物設計（路線 1，可選升級 2）

- 廣播：可連線廣播（換圖）與不可連線尋物廣播分時；尋物廣播用
  每 15-30 分鐘輪換的隨機位址/識別碼，App 端做端到端加密回報。
- 響鈴：App 連線下指令後蜂鳴器響，**韌體提供靜音設定與音量/次數上限**，
  直接修掉原廠被罵最慘的「換圖必嗶」。
- 升級路：韌體把尋物抽成 `finder` 模組介面，將來換上認證堆疊時
  不用改圖片/面板邏輯（見 `firmware/src/finder.h`）。

## 若你要走認證（路線 2 的第一步清單）

1. 公司登記與品牌（不能用 Kodak 字樣）。
2. Apple MFi 申請 → Find My 技術啟用 → Product Plan/PPID。
3. Google Find Hub 合作夥伴申請。
4. 選已支援雙堆疊的 SoC/SDK（如 Nordic nRF Connect SDK 的 finder 範例）。
5. 預估時程以「季」為單位，費用與 NDA 文件向官方窗口確認，不寫猜測數字。
