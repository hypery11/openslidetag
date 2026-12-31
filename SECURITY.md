# OpenSlideTag security policy

[繁體中文](#繁體中文) · [OpenSlideTag](README.md)

Please report a problem privately if it could let someone control a device without consent, obtain pairing data, view private photos or infer someone’s location. **Keep the details out of public issues, pull requests, discussions and commits.**

## Report a concern privately

1. Look for **Report a vulnerability** under **Security** or **Security and quality** on the [repository](https://github.com/hypery11/openslidetag). If the button is available, use [GitHub’s private reporting form](https://docs.github.com/en/code-security/how-tos/report-and-fix-vulnerabilities/report-privately).
2. If the button is missing, open a blank issue with only the words “Please provide a private security contact.” Omit the affected feature, attachments and technical details. Wait for a private channel before sharing them.
3. Follow up in the same private channel so the maintainers can coordinate a fix, verification and disclosure.

## What to include

- The affected component and version or commit. Include the relevant OS, browser, Python or device firmware version.
- Preconditions, the shortest steps to reproduce the issue, what you expected and the actual impact. Mention whether physical access or an existing pairing is necessary.
- A small example using synthetic data, or a short redacted excerpt. Include a workaround if you know one.

Even in a private report, remove real keys, tokens, device identifiers, locations and personal photos. Leave out vendor APKs, complete firmware images, full Bluetooth scans and other people’s data.

## Scope and versions

This policy covers the web studio, local server, Python tools and OpenSlideTag’s own firmware and hardware designs. We prioritize the latest code on the default branch. For an older build, include its version or commit. We haven’t committed to a backport policy or a fixed patch schedule.

Only test equipment you own or have explicit permission to use. Report issues specific to a manufacturer’s device, third-party service or finding network to that provider.

For routine connection problems, color differences or documentation fixes, see [Contributing](CONTRIBUTING.md). If you’re unsure whether a problem affects security, start privately.

## 繁體中文

[English](#openslidetag-security-policy) · [專案首頁](README.zh-Hant.md)

若問題可能讓他人未經同意操作裝置、取得配對資料、讀取私人照片或推知位置，請私下通報。**請勿在公開 Issue、PR、討論區或提交紀錄中公開漏洞細節。**

### 如何私下通報

1. 在本專案的 GitHub 頁面打開 **Security and quality**（或 **Security**）。若看得到 **Report a vulnerability**，請透過該表單送出私人報告。可參考 [GitHub 私下通報說明](https://docs.github.com/en/code-security/how-tos/report-and-fix-vulnerabilities/report-privately)。
2. 若沒有此按鈕，請開一則空白 Issue，內容只寫「請提供安全問題的私下聯絡管道」。取得管道後再私下提供細節。請勿在該 Issue 上傳附件或描述受影響的功能。
3. 請在同一個私人管道補充資訊，與維護者協調修正、驗證與公開時機。

### 報告內容

- 受影響的元件、版本或 commit，以及相關的作業系統、瀏覽器、Python 或裝置韌體版本。
- 發生條件、最少重現步驟、預期行為、實際影響，以及是否需要實體接觸或既有配對。
- 可用合成資料重現的範例，或去識別化的少量紀錄。若有已知的緩解方式，也請一併說明。

即使在私人報告中，也請移除真實金鑰、權杖、裝置識別碼、位置和私人照片。請勿附上原廠 APK、完整韌體、完整藍牙掃描紀錄或其他人的資料。

### 適用範圍與版本

- 本政策涵蓋 OpenSlideTag 的網頁控制台、本機伺服器、Python 工具、自有韌體與硬體設計。
- 專案仍在開發中，優先確認預設分支的最新程式碼。若在舊版發現問題，請附版本或 commit。目前未承諾舊版回補或固定修補時程。
- 只在自有或明確獲授權的設備上驗證問題。若問題僅涉及原廠產品、第三方服務或尋物網路，請使用相應供應商的安全通報管道。

一般連線失敗、顯色差異或文件錯誤可依[貢獻指南](CONTRIBUTING.md#繁體中文)回報。若無法判斷是否涉及安全風險，請先採用私人管道。
