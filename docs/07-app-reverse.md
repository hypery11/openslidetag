# 07 App 逆向（APK 實拆，2026-12-28）

方法：從 RETO 官方落地頁 `kodakmemorylink.retopro.co` 的 `/api/app/latest`
取得官方直連 APK，SHA-256 與官方公告比對一致後以 jadx 1.5.6 + apktool 3.0.3 靜態拆解。
不執行 APK 本體、不散布反編譯碼；本文件只記錄協定與架構事實。

## 樣本資訊（證實）

| 欄位 | 值 |
|---|---|
| 檔案 | `captures/apk/KODAK_Memory_Link_1.0.2.102.apk`（139,081,613 B）|
| SHA-256 | `0c58ca60f6328c78b221a88c1d0f2e4a4165a6de871d9c2ba99e0e4945abf6a5`（與官方 API 一致）|
| Package / 版本 | `co.retopro.memorylink` / 1.0.2.102（Play 版為 1.0.1.91）|
| 架構 | Expo（React Native + Hermes bytecode v98，`assets/index.android.bundle` 7.1 MB）+ 原生模組 |
| Expo 設定外洩 | `assets/app.config` 明文含 slug、owner、EAS projectId、Apple Team ID 與微信 scheme 等客戶端可見設定（實值已遮罩） |
| 登入/後端 | Clerk、Supabase、阿里 OSS（具體主機名已遮罩）|

## 原生層地圖（供應鏈核心）

| 模組 | 內容 | 結論 |
|---|---|---|
| `com.xt.pro.BLEControlJni` + `libBLEControl_jni.so` | 全部 BLE 指令產生器（Get*Order）、PicDither 1-9、GetPicE6Data | 指令與抖動在原生層，JS 只是 UI |
| `com.xt.xtandroidbleditherprotocol.*` | XTE/XTEK 協定（Java 明文，未混淆到不可讀）| 協定可完整重建，見 04 章 |
| `com.xt.DitherJni` + `libxt_dither.so` | 抖動演算法、PicSpecWhiteList（裝置型號白名單）| 裝置相容性由型號表決定 |
| `libxt_dither_ble_protocol.so` | `NativeDither.process` 單一入口 | 抖動第二實作 |
| `libslidetag_demo_image.so` | `xt9_*` 場景感知抖動（天空/膚色/植物偵測）| 原廠圖好看的關鍵在場景抖動，不是面板 |
| `com.xt.xthh4.*` | XT/HH 通用電子價簽 SDK（fastble、NFC、ESL）| SlideTag 是價簽平台改的防丟器 |
| `co.retopro.memorylink.bridge.*` | Reto 自有橋：綁定、雙身分、DFU、行事曆排程 | Reto 只做最上層產品邏輯 |

## 裝置身分（決定性證據）

`XTDeviceInfoProvider` 型號表第 **166** 號即 SlideTag 平台：

```
166, T015D004, "T015E6BA 1.54寸防丢器", 1.54", 240x240, BWRYGB, 藍牙,
"翌虹提供的IC", ..., "定制翌虹-1.54 6色防丢器"
```

- 面板料號 **T015E6BA**，主板 **T015D004**，韌體檔名同號（見 12 章）。
- 同表其他 1.54" E6 防丟器（151 公板/160 自研/162 Pay buddy/65526 泰凌微/
  65528-65530 百瑞）顯示這是**一整個防丟器方案生態**：換主控（泰凌微 Telink、
  百瑞、翌虹）就能出同功能產品。OpenSlideTag 選型可參考這張表。

## 雙身分綁定（App 最複雜的部分）

Bridge 層維護 `identitiesBySlideTagModel`、`listedSlideTagRadios`、
9 組 3-byte 型號鍵（`0A6E5D, 1A732B, 28B72F, 556013, 71E437, A1CC44, B695D8, BC347F, EE90F8`），
並以 `deviceNumber==166` 或廣播含 `slidetag` 字樣、或 MAC 前綴 `4B10` 認裝置。
這說明每台 SlideTag 在 App 眼中有「XT 刷圖身分」與「尋物/DFU 無線身分」兩組識別，
App 要把兩者綁成一台 — 這也是使用者覺得配對流程「乾淨」或「怪」的原因。
9 組型號鍵與 9 款盲盒外型的對應關係是合理推測，待實機廣播驗證。

## 權限與行為（Manifest 證實）

藍牙（SCAN/CONNECT）、定位、NFC、相機、錄音、精確鬧鐘、開機完成、
前景服務都有。NFC 用途：`NFC is required to bind and brush NFC devices`
（碰觸綁定/刷圖），韌體含 FM11 NFC 程式，但三讀取器實測零售機無回應（見 03 章結案），
應視為平台功能而非本機規格，先前寫法已修正。後台行為：藍牙 central 背景模式 +
`PhoneBrushJobService/AlarmReceiver` 定時刷圖（行事曆/倒數自動更新）。

## 給 OpenSlideTag 的教訓

1. 不要學 Expo 明文 `app.config` 外洩後端資訊；金鑰不進客戶端。
2. 抖動要做場景感知（xt9 的天空/膚色保護），素 Floyd-Steinberg 會輸原廠。
3. 雙身分綁定是配對痛苦來源；自有產品單一 GATT 解決，不要分兩套身分。
