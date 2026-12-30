# 01 產品全景：KODAK SlideTag（RETO STK01）

## 一句話定位

RETO Production（Kodak 授權商，做過爆紅的 Kodak Charmera）出的鑰匙圈：
外型仿 1935 年 Kodachrome 幻燈片框，中間 1.54" 六色電子紙顯示照片，
同時是支援 Apple Find My 與 Google Find Hub 的 BLE 尋物標籤。
2026-11-22 開賣，單顆盲盒 US$34.99，八顆一盒 US$279.92。

## 已證實規格（多來源交叉）

| 項目 | 規格 | 來源 |
|---|---|---|
| 型號 / FCC ID | STK01 / `2BXNB-STK01` | FCC 申請 2026-11-09 |
| 廠商 | RETO Production Limited（香港九龍灣）| FCC Grantee 2BXNB |
| 尺寸 / 重量 | 39.3 × 46 × 7.58 mm / 16.6 g | RETO / 多家媒體 |
| 螢幕 | 1.54"，240×240，六色 E Ink | RETO |
| 面板技術（高可信推定）| E Ink Spectra 6（E6）| 同尺寸同解析度面板比對，見 05 章 |
| 照片容量 | 最多 12 張，可單張/每日輪播幻燈片 | Memory Link App 說明 |
| 換圖連線 | Bluetooth 5.4，App 需保持前景、手機勿鎖屏 | 台灣 Kodak 教學頁 |
| 尋物 | Apple Find My（iOS）/ Google Find Hub（Android 9+）| RETO |
| 蜂鳴器 | 約 75 dB（10 cm 量測說法不一）| 媒體/FCC 週邊報導 |
| BLE 距離 | 開闊約 30 m | RETO |
| 電池 | 使用者可換 CR2032 鈕扣電池（預裝）| RETO |
| 低電量 | <10% 警告（App 顯示）| 報導 |
| 防護 | IP54（防塵防潑，不防水）| RETO |
| 按鍵操作 | 背面按鈕連按兩下切下一張 | 台灣 Kodak 教學頁 |
| 內容模式 | 照片、QR Code、名牌（姓名/電話/Email/備註）、待辦、行事曆、倒數 | App/媒體 |
| 包裝 | 盲盒：8 款常規 + 1 款隱藏（約 1/64），含鑰匙圈、CR2032、收藏海報、紙幻燈片框、迷你膠片條 | 媒體開箱 |
| App | KODAK Memory Link，iOS/Android 免費 | App Store id6795052544 |
| 續航宣稱 | 約 6 個月至 1 年（視換圖/尋物頻率）| 媒體引述 RETO |

App Store 現況（2026-12 查得）：RETO PRODUCTION LIMITED 發行，
iOS 需 17.0+、約 88.5 MB、版本 1.0.1.92（12 月初），評分約 3.1（9 則）。
使用者評論集中抱怨：每次換圖/同步完成都大聲嗶嗶，且沒有靜音選項；
每日自動輪播也會嗶一聲。這是 OpenSlideTag 必修的第一課（見 08 章）。

## 產品邏輯拆解

1. **情緒價值**：幻燈片框造型 + 盲盒收藏（8+1 款），本質是「可展示的收藏品」。
2. **實用價值**：電子紙照片（斷電保持、陽光下可讀）+ 尋物，解決「鑰匙圈沒用」的問題。
3. **成本結構**：US$35 零售要能賺錢，整機 BOM 必須壓在約 US$10-14（見 09 章估算），
   所以主控大概率是整合 BLE SoC 單晶片方案，而非雙晶片。
4. **生態綁定**：換圖只能用 Memory Link App；尋物借 Apple/Google 網路，
   RETO 不需自建尋物雲，這是它能賣 $35 的關鍵。

## 競品座標

| 產品 | 顯示 | 尋物 | 價格帶 | 差異 |
|---|---|---|---|---|
| Apple AirTag | 無 | Find My（UWB 精準）| US$29 | 無顯示、不可換電池外殼設計不同 |
| Tile / Chipolo | 無或極簡 | 自有/Find My 款 | US$25-35 | 無照片顯示 |
| Kodak SlideTag | 1.54" 六色電子紙 | Find My + Find Hub | US$34.99 | 顯示+雙網路+盲盒 |
| OpenSlideTag（本專案）| 同級面板 | 自有 BLE + 認證選配 | 目標 BOM 控制 | 全開源、可自製內容 |

## 資料可信度分級（本專案全程遵守）

- **A 證實**：FCC 文件、App Store 頁、RETO/台灣 Kodak 教學頁、多家媒體一致。
- **B 高可信推定**：面板型號、SoC 候選（有尺寸/功耗/生態證據，但未讀到絲印）。
- **C 待實機驗證**：GATT UUID、換圖封包格式、韌體更新方式、實際晶片型號。
  本次在本機的 BLE 即時掃描未發現 SlideTag 廣播（見 04 章紀錄），故 C 級項目不造假。
