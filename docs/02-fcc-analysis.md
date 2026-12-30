# 02 FCC 逆向：2BXNB-STK01

## 申請基本資料（已證實 A 級）

| 欄位 | 值 |
|---|---|
| FCC ID | `2BXNB-STK01` |
| Grantee Code / Product Code | `2BXNB` / `STK01` |
| 申請人 | RETO Production Limited（FRN 0038767182）|
| 設備名稱 | KODAK SlideTag Keychain Photo Display and Tracker |
| 申請日期 / 核准 | 2026-11-09 Original Equipment |
| 頻段 | 2402-2480 MHz（BLE 2.4 GHz ISM）|
| 發射功率（FCC 摘要）| 約 0.001047 W 等級（15C）— 低功率 BLE，符合鈕扣電池裝置量級 |
| 測試機構 | Shenzhen Microtest Co., Ltd.；TCB 為 LGAI (APPLUS, Spain) |

## 公開文件清單（Exhibits）

| 文件 | Document ID | 大小 | 逆向價值 |
|---|---|---|---|
| User Manual | 9796627 | 185.6 KB | 按鍵、配對、關尋物等官方操作 |
| Internal Photos | 9796619 | 2.7 MB | **最高價值**：PCB 正反、晶片絲印、天線 |
| External Photos | 9796618 | 2.7 MB | 外觀、盲盒款式、電池倉 |
| ID Label / Location | 9796617 | 45.6 KB | FCC ID 貼紙位置、型號印刷 |
| Test Setup Photos | 9796624 | 2.2 MB | 輻射測試擺位（幫助判斷天線位置）|
| Antenna Specification | 9796626 | 1.3 MB | 天線型式/增益（判斷 PCB 天線或陶瓷天線）|
| Test Report | 9796625 | 5 MB | 頻道、功率、頻譜遮罩實測值 |
| RF Exposure | 9796623 | 336 KB | SAR 豁免計算 |

保密文件（Metadata only，外部拿不到全文，屬正常）：Block Diagram、
Schematics、BOM/Parts List、Operational Description。這些被 RETO 申請保密，
所以「完整電路圖」只能靠拆機抄板或量測，不能指望 FCC 公開。

## 本次抓取紀錄（誠實紀錄）

- 2026-12-28 以程式自動抓 `fccid.io` 與 `apps.fcc.gov` 均被擋：
  fccid.io 回機器人安全檢查頁，FCC 官方回 403。這是網站防爬，不是文件不存在。
- 正確做法：你用一般瀏覽器開啟 FCC ID 頁面，逐一點 Internal Photos /
  External Photos / User Manual 下載 PDF，放到 `captures/fcc/`。
  檔名建議：`fcc_internal_9796619.pdf`、`fcc_external_9796618.pdf`、
  `fcc_manual_9796627.pdf`、`fcc_antenna_9796626.pdf`、`fcc_testreport_9796625.pdf`。
- 放好後執行（之後補的腳本會自動抽圖）：先人工翻 Internal Photos，
  把每顆 IC 的絲印抄進 03 章的表格，不要靠 OCR 猜。

## 從 FCC 能先推出的硬結論

1. **只有 2.4 GHz 一個射頻**：沒有 UWB、沒有 NFC、沒有 GPS、沒有蜂窩。
   尋物完全靠 BLE 廣播借 Apple/Google 的手機網路回報位置，與 AirTag 的
   UWB 精準尋向不同，SlideTag 只能「最後位置 + 響鈴」。
2. **功率量級是鈕扣電池友善型**：約 1 mW 等級發射，配合 CR2032 合理；
   若實測平均電流過大，續航 6-12 個月就不成立，量產前要實測睡眠電流。
3. **天線大概率是 PCB 板載天線或小型陶瓷天線**：7.58 mm 厚度與塑膠殼
   不太可能用外接天線；Antenna Spec PDF 一看便知，抄板時照抄天線淨空區。

## 自己送 FCC 要注意（OpenSlideTag 量產）

- 自有品牌送 FCC Part 15C（BLE）+ 歐盟 CE RED + 台灣 NCC，時程與費用見 09 章。
- 若沿用已認證的 BLE 模組（如 Nordic 模組的模組化認證），整機仍要做
  無意輻射（Part 15B）與天線變更評估，不能直接套用原廠 FCC ID。
- FCC ID 必須是自己公司的 Grantee Code，不能印 `2BXNB-STK01`。
