# 參與 OpenSlideTag

歡迎修正文件、改善[網頁控制台](web/README.md)與 [Python 工具](tools/)，或提供可重現的實機觀察。只想試用時，先看 [README 快速上手](README.md#快速上手)。

## 選擇回報方式

先搜尋現有 Issue。若已有相同問題，請在原討論補上新證據。建立 Issue 時，可依目的選擇表單。

| 表單 | 最有幫助的資訊 |
| --- | --- |
| 錯誤回報 | 版本、最少重現步驟、預期與實際結果。連線問題請附配對狀態。 |
| 功能提案 | 想完成的操作、目前限制，以及如何判斷改善有效。 |
| 實機驗證 | 裝置型號、測試條件、量測單位、次數及觀察結果。可引用[測試計畫](docs/11-test-plan.md)的項目編號。 |

**安全漏洞請依 [SECURITY.md](SECURITY.md) 私下通報。** 公開 Issue、PR 與附件都可能被其他人下載。

## 在本機驗證

從專案根目錄執行下列指令。[CI](.github/workflows/ci.yml) 使用 Python 3.12 和 Node.js 24。這四項檢查只需 Python 標準函式庫與 Node.js，無須安裝套件、開啟藍牙或連接裝置。

```sh
python3 -m compileall -q tools
python3 tools/xte_protocol.py
node --check web/app.js
node --check web/server.mjs
```

成功時，協定自檢會印出 `xte_protocol self-check OK`，其餘三項通常沒有輸出。請依改動內容補做相關驗證。

- 修改**網頁**後，執行 `npm --prefix web start`，開啟 [localhost:8787](http://localhost:8787)，在未連線時產生六色塊或文字卡預覽。介面變更可附去識別化的截圖。
- 修改**影像轉換**後，依 [README](README.md#快速上手) 安裝套件並轉換範例圖，檢查 PNG 尺寸、顏色和原始幀長度。
- 做**實機測試**時，請先確認有權操作裝置並選擇可覆寫的槽位。分別記錄指令回應與面板實際顯示。`tools/test_all.py` 會改寫槽位並呼叫相機，CI 不會執行它。
- 更新**文件與硬體設計**時，請檢查相對連結與指令，註明資訊來源，依[資料可信度分級](docs/01-product-overview.md)區分已證實、推定與待驗證的內容。

## 送出 Pull Request

1. 從預設分支建立工作分支，每個 PR 聚焦一項改動。跨模組設計可以先用 Issue 討論。
2. 逐項加入要提交的檔案，例如 `git add -- README.md`。執行 `git diff --cached --check` 檢查空白字元，再用 `git diff --cached` 審閱內容。
3. 若改變使用方式或相容性，更新相關文件，並在 [CHANGELOG.md](CHANGELOG.md) 的「未發布」補上一則使用者能理解的說明。
4. 提交並推送工作分支，依 [PR 模板](.github/PULL_REQUEST_TEMPLATE.md)寫明目的、關聯 Issue、測試結果、未測項目及風險。純文件修正可簡述連結與內容的檢查結果。

## 可公開的資料

提交前請用 `git diff --cached --name-only` 核對檔案清單。[.gitignore](.gitignore) 已排除 `captures/ble/`、`captures/photos/` 與 `firmware/ghidra/`，但手動壓縮或強制加入仍可能帶入，請逐一確認紀錄、照片與其他二進位檔適合公開。

- 只提交有權分享的原創內容。原廠 APK、OTA、韌體映像、反編譯原碼與商標圖案請留在本機。參見[授權說明](README.md#授權)及[法律與智慧財產權](docs/10-legal-ip.md)。
- 分享 BLE 紀錄時，只擷取必要片段。移除附近其他裝置、MAC 位址、CoreBluetooth 裝置 UUID、序號、配對金鑰與權杖。
- 分享照片前，請移除定位中繼資料，遮蔽可辨識個人的影像、名牌、條碼與 QR Code。可用[測試圖](assets/test_quadrants_preview.png)代替私人照片。
