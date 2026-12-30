# 18 公開發布前的個資與識別碼審計

> 處理狀態（2026-12-30）：A1–A7 已遮罩或移除；B1/B2 已用 `.gitignore` 排除
> `firmware/ghidra/`、`captures/apk/firmware_latest.json`、`captures/README.md`，
> CONTRIBUTING 與上線清單的說明已同步校正。本機原始研究資料保留不動。

**2026-12-30｜建議先暫緩整包公開。** 先遮罩 A1–A3 的實機資料，再確認 B1–B2 的發布範圍。這份報告不重刊原始識別值，受查檔案保持原樣。下列「移除」指從公開版本排除，原始研究資料可留在私有工作區。

| 類別 | 數量 | 判讀 |
| --- | ---: | --- |
| 高風險 | 3 | 2 處確認為實機 MAC 和序號，另 1 處實測廣播可能含位址。 |
| 中風險 | 1 | 第三方 App 的開發者帳號及應用識別資料。 |
| 低風險 | 3 | 後端主機名、測試名片與本機工作路徑。 |
| 另列的發布範圍問題 | 2 | 反編譯產物、未被忽略規則涵蓋的擷取檔名。 |

A1–A7 按資料用途計數，相同測試名片在三處出現只算一項。B1–B2、執行時才產生的紀錄及下方可保留項目不計入這 7 項。路徑相對於專案根目錄，行號從 1 起算。同一檔案的後續行號以 `:行號` 簡寫。

## 公開前的內容處理建議

| 編號 | 檔案與行號 | 風險與依據 | 建議處理 |
| --- | --- | --- | --- |
| A1 | `docs/15-fmna-architecture.md:85` | **高**。`AT+MAC` 的回覆含完整 6 位元組位址，並說明與另一個裝置識別欄位的關聯。可用來串連同一實機的多次紀錄。 | **遮罩**。整段值換成 `MAC: <REDACTED>`，保留指令與「有回覆」的結果即可。 |
| A2 | `docs/15-fmna-architecture.md:136`，另見 `:142` | **高**。`AT+SN` 的回覆含完整實機序號。第 142 行另描述序號與位址片段的關係。若只遮首尾幾碼，仍可能跨表比對。 | **遮罩**。將完整值換成 `SN: <REDACTED>`。需串連測試時改用獨立樣機代號，不沿用序號片段。 |
| A3 | `docs/04-ble-protocol-reverse.md:91`，欄位定義見 `:30` | **高，欄位待確認**。原始 XT 廣播包含完整尾端 6 位元組。同章將此欄定義為 MAC。其值與 A1 不同，不能據此認定為同一位址，也不能據此排除識別風險。 | **遮罩**。用 `[6 bytes redacted]` 取代尾碼，或只列已解讀的型號、電量與版本。可重跑的範例請改用合成封包。 |
| A4 | `docs/07-app-reverse.md:15` | **中**。Expo 專案別名、擁有者帳號、Apple Team ID 與微信應用程式的 URL scheme 可串連第三方開發者和專案。EAS `projectId` 只出現欄位名稱，未見其值。 | **遮罩**。保留欄位名與「客戶端可見設定」的結論，移去實值。這些識別碼本身不足以證明登入憑證外洩。 |
| A5 | `docs/07-app-reverse.md:16` | **低**。登入與物件儲存服務列出具體主機名，另有雲端服務的萬用網域。可辨識服務配置，未見內網位址、租戶密鑰或帶憑證的網址。 | **遮罩**。公開架構說明可只列服務商和用途。需保留可重現的公開來源時，與下載來源分開處理。 |
| A6 | `web/index.html:83–85`、`tools/test_all.py:163`、`docs/11-test-plan.md:48` | **低，疑似範例**。三處共用一個名字。網頁還預填完整手機號碼格式與短信箱，Python 測試用縮短的電話，文件只摘錄姓名及欄位名。無證據證實聯絡方式屬於真人。 | **遮罩**。用 `Demo User`、`09XX-XXX-XXX` 和 `demo@example.com` 取代對應欄位。網頁預設值會隨 Pages 公開。 |
| A7 | `docs/13-firmware-deep-reverse.md:47` | **低**。記下分析機的暫存專案路徑，沒有使用者名稱或內部主機名。這項本機狀態對其他讀者沒有重現價值。 | **移除**。刪去該機的路徑與續作狀態，保留第 48 行的工具說明。 |

## 發布範圍另有兩項要確認

### B1　韌體分析輸出可能被整批加入

**建議移除** `firmware/ghidra/` 的 10 個衍生檔，先保留自行撰寫的介面、測試與分析摘要。第 13 章說明這批檔案源自原廠 OTA。公開整批反編譯結果與專案的乾淨室及投稿原則有衝突，未確認散布授權前不宜打包。這項風險與有無找到可用金鑰分開判斷。

| 類型 | 檔案與行號 | 判斷 |
| --- | --- | --- |
| 反編譯程式 | `firmware/ghidra/adv_callers.c:2–188`、`firmware/ghidra/adv_functions.c:2–1975`、`firmware/ghidra/config_cp.c:2–111` | 含還原的函式內容。 |
| 反編譯程式 | `firmware/ghidra/factory_callers.c:2–14`、`firmware/ghidra/factory_callers2.c:2–89`、`firmware/ghidra/factory_funcs.c:2–190`、`firmware/ghidra/key_functions.c:2–5011` | 同屬原廠韌體衍生輸出。檔名含 `key` 不代表檔內有可用密鑰。 |
| 批次匯出資料 | `firmware/ghidra/firmware_strings.txt:1–2061`、`firmware/ghidra/functions.txt:1–2380`、`firmware/ghidra/string_xrefs.txt:1–80` | 完整字串、函式清單及交叉引用。公開文件可只保留必要的研究結論。 |

依據見 `README.md:105`、`README.en.md:111`、`CONTRIBUTING.md:46` 和 `docs/17-launch-checklist.md:9`。`firmware/.gitignore:1` 只排除建置目錄。若採納此項，應同步調整 `docs/13-firmware-deep-reverse.md:3–7`、`:44` 對本機產物的連結與指示。

### B2　擷取目錄有兩個檔名未被目前規則涵蓋

**僅列檔名，未讀取 `captures/` 任何檔案內容，包含該目錄的 README。** 共 48 個檔名。依 `.gitignore:1–10`，`ble/` 的 22 個、`photos/` 的 21 個及 `apk/` 的 3 個套件或映像符合排除規則。其餘 2 個如下。未讀檔案沒有可引用的內容行號，以下列出相關規則與發布指令的行號。

| 檔名與相關行號 | 風險 | 建議處理 |
| --- | --- | --- |
| `captures/apk/firmware_latest.json`，見 `.gitignore:1–3` | 檔名顯示可能是更新資訊。內容及是否含帶參數的下載網址均未知。 | **移除**。先排除於發布包，待內容經獨立審閱，再決定是否需提供公開摘要。 |
| `captures/README.md`，見 `.gitignore:1–10` | 只知檔名。無法確認有無實測值、路徑或附件連結。 | **移除**。在內容另經審查前，先不納入公開清單。 |

`docs/17-launch-checklist.md:25–27` 採用 `git add .`，上面兩個檔案與 B1 的匯出檔均可能一併加入。建議改為逐檔選取並核對待提交清單。`CONTRIBUTING.md:44` 仍寫 BLE 與照片目錄未被排除，和 `.gitignore:5–6`、`docs/17-launch-checklist.md:7–8` 不一致。建議校正說明，保留人工檢查。手動壓縮整個工作目錄也可能收進已忽略的檔案。

## 公開程式後，哪些輸出仍須去識別化

以下是工具的輸出行為與文件指示。建議保留工具本身，依下表處理要貼到 Issue、文件或附件的資料。未連線、未拍攝，也沒有檢視既有擷取內容。

| 檔案與行號 | 可能暴露的資料 | 建議處理 |
| --- | --- | --- |
| `docs/03-hardware-reverse.md:77–80`、`:102` | 拆機流程要求拍序號貼紙，並把序號回填到文件。 | **遮罩**。公開版照片遮住貼紙、條碼和可識別背景，文件用與實際序號無關的樣機代號。 |
| `tools/ble_scan.py:20–33`、`:52–59`、`tools/ble_dump.py:20`、`:35–47` | 掃描可能包含附近其他人的裝置。輸出還包括位址、名稱、原始廣播、特徵值及時間。另存 JSON 時也會寫入。 | **移除**非目標裝置及不必要的原始值。**遮罩**目標裝置的 MAC、CoreBluetooth UUID 與名稱，保留必要的服務 UUID。 |
| `tools/ffe_console.py:24–28`、`:36–42`、`tools/keep_awake.py:39–43`、`tools/send_photo.py:53–58` | 終端機印出位址、名稱、命令或通知。即使只分享一段十六進位資料，也可能保留識別欄位。 | **遮罩**。摘錄行為、狀態碼和必要長度，不貼完整會話。 |
| `tools/capture_camera.py:9–16`、`tools/test_all.py:27`、`:36–43`、`:93–98`、`:150–165`、`:196–208` | 相機可能拍入周遭環境及螢幕，測試會印出裝置位址與回覆，另存照片和結果。 | **移除**原始照片與日誌附件。需要證據時另附裁切去識別的局部圖和結果摘要。 |
| `tools/send_photo.py:40–48`、`tools/eink_convert.py:84–90` | 傳圖時另存固定的暫存預覽。離線工具產生的 PNG 和原始幀均可呈現使用者照片。 | **移除**私人預覽及其對應的二進位幀，範例改用合成圖。 |
| `web/app.js:154`、`:176`、`:182`、`:207`、`:325`、`:340–351` | 畫面可顯示裝置名稱或瀏覽器提供的裝置 ID、收發資料、使用者檔名。這些值在使用時取得。 | **遮罩**。分享截圖前裁去連線狀態、紀錄、檔名與私人預覽。`web/index.html:83–85` 的靜態範例另見 A6。 |

## 容易誤判的識別碼與字串

| 檔案與行號 | 風險判斷及建議處理 |
| --- | --- |
| `docs/04-ble-protocol-reverse.md:11–15`、`tools/firmware_analyze.py:11–13`、`tools/keep_awake.py:21–22`、`tools/send_photo.py:26–27`、`tools/test_all.py:25–26`、`:157`、`web/app.js:4–6` | **保留**。XT 的服務與特徵 UUID 供共用協定辨識，無法據此指向個別受測裝置。 |
| `tools/ffe_console.py:18–20`、`firmware/src/ble_proto.h:6`、`hardware/bom-v1.md:107` | **保留**。分別是 BLE 服務與特徵、設計範例及供應商頁面路徑。連同上列共 22 處標準 UUID 格式字串，未見硬編碼的個別裝置 UUID。 |
| `docs/04-ble-protocol-reverse.md:92–97`、`docs/07-app-reverse.md:46–51`、`docs/11-test-plan.md:36–39`、`docs/15-fmna-architecture.md:77–78` | **保留**。通用廣播名稱、服務識別、型號代碼及 MAC 前綴有助說明機型，未包含完整個別位址。型號代碼不能當作配對密鑰。 |
| `README.md:62–69`、`:99`、`README.en.md:64–71`、`:103`、`docs/01-product-overview.md:14–15`、`:30`、`docs/02-fcc-analysis.md:7–9`、`:20–27` | **保留**。指令使用位址占位符。FCC ID、公司 FRN、文件編號與商店 ID 是產品、公司或公開資料索引。 |
| `docs/07-app-reverse.md:3–4`、`:11–13`、`docs/12-firmware-analysis.md:3–4`、`:10–11`、`hardware/bom-v1.md:79–107` | **保留**。專案列作公開來源的下載路徑、檔案摘要和供應商連結，未見夾帶登入資訊或簽名權杖。與 A5 的後端配置用途不同。 |
| `README.md:32–37`、`README.en.md:34–39`、`web/README.md:12–21`、`web/server.mjs:9`、`:21`、`:32`、`docs/17-launch-checklist.md:29`、`tools/test_all.py:169`、`docs/11-test-plan.md:49` | **保留**。本機開發網址、相對網址解析用的佔位主機、GitHub SSH 範例與測試 QR 網址，未見私人服務位址或個人信箱。 |
| `docs/04-ble-protocol-reverse.md:76–78`、`docs/13-firmware-deep-reverse.md:27–34`、`docs/15-fmna-architecture.md:9–17`、`:49–52`、`tools/xte_protocol.py:10–16`、`firmware/tests/test_xtek.c:15–24` | **保留**。內容為欄位名、相對原始碼路徑、說明或測試向量。未見實際配對密鑰或可用權杖。 |
| `firmware/ghidra/firmware_strings.txt:575–576`、`:636`、`:885–911`、`:946`、`:1029–1036`、`:1056`、`:1565–1566`、`:1589`、`:1675–1676`、`:1768–1772` | **移除原始匯出檔**，依 B1 處理。MAC 格式樣板、序號標題、權杖狀態訊息、規律字元表與匿名 FTP 前綴，未構成實測值或可確認的憑證。 |

## 審計範圍與限制

- 檢查報告新增前的 80 個候選檔案，共 75 個文字檔（16,727 行，按 LF 換行計）、4 個 PNG 和 1 個原始幀。包含中英文 README、其餘根目錄文件與忽略規則、`.github/`、`docs/`、`tools/`、`web/`、`firmware/`、`hardware/`、`assets/`。排除本機快取、建置產物與瀏覽器工作檔。
- 逐行比對識別碼、長字串、聯絡資料、憑證格式、路徑與網址，回查命中位置及欄位語境。未找到可確認的明文私鑰、存取權杖、個別裝置 UUID 或內網網址。未驗證帳號、發送請求或測試憑證。這項結論不涵蓋未讀檔案。
- **保留** `assets/social-preview.png`、`web/social-preview.png`、`assets/frame_test_preview.png` 和 `assets/test_quadrants_preview.png`。逐圖檢查畫面及 PNG 區塊，兩份社群圖位元組相同，未見個人影像、可辨識聯絡資料、EXIF、文字中繼資料或檔尾附加內容。**保留** `assets/frame_test.bin`，28,800 位元組逐像素對應雙色測試圖。這些二進位檔以整檔為單位，無文字行號。
- 現場沒有專案 `.git/`，故未核對暫存區、提交歷史或遠端。發版時另核對最終檔案清單及附件。Pages 的來源由 `.github/workflows/pages.yml:26–42` 指定，網頁預設值和截圖也要分別檢查。
