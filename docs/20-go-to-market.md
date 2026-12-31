# 20 競品地圖與行銷裂變策略

> 研究日期：2026-12-30。價格為公開頁面標價，會隨通路變動，上線文案使用前再核一次。

## 競品地圖

| 產品 | 價格 | 賣點 | 弱點（我們的機會） |
|---|---:|---|---|
| [KODAK SlideTag](https://www.kodak.retopro.co/pages/kodak-slide-tag-support)（RETO） | $34.99 盲盒 / $279.92 八入 | 六色電子紙鑰匙圈，可放 12 張照片 | 原廠說明以 KODAK Memory Link 為主。已有第三方瀏覽器傳圖工具 |
| PhotoTag（Kickstarter 2025） | 眾籌 ~$40 → 通路 $88-108 | 「全球首款彩色 E Ink 追蹤鑰匙圈」；四色 | 通路加價近 3 倍；封閉 App；品牌弱 |
| Gloryang E-paper Tag（Kickstarter） | 眾籌中 | 彩色 E Ink 自訂圖；雙網尋物 | 尚未出貨驗證；封閉 |
| Aura | ~$40 眾籌 | 10 個月續航 | 新創無口碑；封閉 |
| Moka E-Ink Album/Tracker | 眾籌 HK$304,844 | 隱私敘事、相簿+追蹤 | 定位分散；封閉 |
| KEEP（Lovebox） | 眾籌 $30 起 | 情感訊息鑰匙圈；Lovebox 出貨量背書 | 只做訊息，不做照片追蹤 |
| Oscanna E-Ink Smart Tag | $21.99 | 最便宜；Find My/Hub 行李牌 | 顯示功能陽春；無照片玩法 |
| 白牌 1.54" 四色鑰匙圈 | ~£22 | 便宜 | 無品牌、無軟體體驗、無尋物網路 |
| AirTag / Chipolo / Pebblebee | $28-35 | 尋物網路成熟 | 沒有螢幕、沒有情感價值 |

也會出現在裝置搜尋結果的工具與教學

| 產品 | 形態 | 強項 | 與我們的差異 |
|---|---|---|---|
| [SlideTag Studio](https://github.com/umsie121/slidetag-studio) | 網頁工具 | 用 Claude 設計圖片，透過 Web Bluetooth 傳送 | 我們示範使用自己的照片、本機轉色和指定槽位 |
| [Slide Tag Web Configurator](https://github.com/sawaYch/slide-tag-web-configurator) | 開源網頁工具 | 專案介紹直接點出相容裝置 | 我們把實機步驟、六色比較和免硬體試傳放在同一頁 |
| [SlideTag.org](https://slidetag.org/) | 裝置說明網站 | 涵蓋照片、設定和常見問題 | 我們聚焦照片傳輸，讀完即可操作 |

## 讓已買裝置的人找到傳圖工具

用「Send photos to your KODAK SlideTag from a browser」說清楚誰可以用、能做什麼。產品名維持 OpenSlideTag，裝置名只用於相容性說明。以下是待驗證的搜尋意圖，沒有假設搜尋量。

| 使用者的問題 | 分享入口 | 讀者能直接做的事 |
|---|---|---|
| How do I upload photos to my KODAK SlideTag without the app? | [英文傳圖指南](https://hypery11.github.io/openslidetag/kodak-slidetag.html) | 檢查瀏覽器、喚醒裝置、挑一個可覆寫的槽位 |
| 柯達 SlideTag 怎麼傳照片？藍牙連不上怎麼辦？ | [繁中教學與排錯](https://hypery11.github.io/openslidetag/kodak-slidetag-zh-hant.html) | 查 iPhone 支援、連線排錯與刷新時間 |
| 我想先看自己的照片轉成六色會怎樣 | [直接試用模擬器](https://hypery11.github.io/openslidetag/?demo=1) | 換圖、切換抖色、試傳或下載 PNG |
| STK01 的藍牙傳輸怎麼做？ | [協定筆記](04-ble-protocol-reverse.md)和[實測紀錄](../ROADMAP.md) | 複核資料格式及速度限制 |

分享六色比較時用同一張照片，讓讀者觀察抖色前後的天空和倒影，再問他會選哪張。配圖和數字見[發布稿](21-launch-copy.md)。若提到 1.07 秒，必須註明這是單台裝置一次 BLE 傳輸的結果，電子紙刷新另需約 30 秒。8 ms 是該次成功的寫入間隔，其他裝置或環境仍可能需要降速。

## 裂變迴圈（設計成產品功能，不只是廣告）

1. **遺失名片模板**：一鍵產生「撿到請聯絡我」名片（含 QR）。每張被秀出來的
   名片都是活廣告，模板頁尾小字帶專案名（可在編輯器關掉，預設開）。
2. **圖案/殼設計社群庫**：開放投稿六色圖案包與殼設計，下載頁帶作者署名與
   分享連結；投稿者的粉絲會自己傳播。
3. **情侶/寵物/旅行三種情境包**：預載範例圖 + 文案模板，讓第一次使用者
   30 秒內做出會想拍照分享的畫面（新版 studio 已有範例圖，是現成基礎）。
4. **GitHub 即通路**：README 的演示 GIF、線上即開的控制台、good first issue，
   把「星星」變成開發者分發；Show HN 與 Hackaday 投稿安排在同一個發布週。
5. **盲盒痛點內容**：抽到重複款的真實開箱文/迷因，對比「自己選圖、自己選殼」。
   注意只陳述事實，不攻擊品牌、不使用 Kodak 商標當自家產品名。

## 通道與節奏

| 週 | 動作 |
|---|---|
| W1 | 控制台楔子發布：Show HN、r/eink、r/Android、X 連續短影音（15 秒傳圖實拍） |
| W2 | 逆向長文（部落格 + Hackaday tip 投稿）、PTT/Mobile01 台灣社群版 |
| W3 | 圖案社群庫上線、模板分享連結、Product Hunt 預告頁收集訂閱 |
| W4 | Product Hunt 正式發布 + 自製硬體預購頁（早鳥名單）、Kickstarter 預覽頁 |

### 怎麼判斷品牌搜尋有沒有帶來流量

2026-12-31 已用 Search Console 的「網址檢查」逐一確認工作室和兩篇教學均已編入索引。這只表示頁面有機會出現在搜尋結果中。要知道使用者搜尋哪些字、點進哪一頁，請看[搜尋成效報表](https://support.google.com/webmasters/answer/7576553?hl=zh-Hant)。

在「查詢」選自訂規則運算式，分次套用。單搜 `slidetag` 也會匹配 `OpenSlideTag`，容易高估裝置名稱帶來的流量。

| 想知道的事 | 查詢篩選條件 |
|---|---|
| 有多少搜尋明確提到 Kodak、柯達或型號？ | `(?i)(kodak\|柯達\|stk[ -]?01)` |
| 有多少搜尋直接提到 SlideTag，包括有空格或連字號的寫法？ | `(?i)(^\|[^a-z])slide[ -]?tag` |
| 有多少人已知道開源專案名稱？ | `(?i)open[ -]?slide[ -]?tag` |

同一查詢可能提及多個名稱，三組數字不能相加。分頁比較兩個完整七天的曝光、點擊和點閱率，另記 Product Hunt 等發布日期。資料不足就先保留原始數字。

有曝光但點擊低，先檢查搜尋標題是否對應提問。有點擊卻反覆收到同一個操作問題，就把解法提前。[GitHub Traffic](https://docs.github.com/en/repositories/viewing-activity-and-data-for-your-repository/viewing-traffic-to-a-repository)只看儲存庫活動。現有工作室沒有埋點，無法由 UTM 或 GitHub 瀏覽量推算成功傳圖次數。

## 定價（自製硬體）

- 目標零售價 ≤ $34.99 與 SlideTag 同價，但「自選殼色、免盲盒、開源可修」；
  早鳥 $29 鎖定首批。BOM 依 [hardware/bom-v1.md](../hardware/bom-v1.md) 詢價後回填毛利表。
- 先賣「開發版套件」（DK 驗證組合）給 maker 市場，量小但口碑密度高，
  再進消費版殼體。

## 紅線

- 不宣稱 Find My / Find Hub 認證；相容敘述只用敘述性用法（works with…），
  產品名與視覺不用 Kodak/Reto 商標元素。
- 不宣稱未實測數據（續航、防水、距離）；量測方法公開（見 ROADMAP 傳輸章節）。
- 不散布原廠韌體與反編譯碼（已在發布審計處理）。
