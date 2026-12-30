# 17 GitHub 上線清單

把本專案從本機資料夾變成公開 GitHub 專案的步驟。按順序做，每步都有驗證點。

## 1. 建倉庫前

- [ ] 確認 `captures/ble/`、`captures/photos/` 不進版控（`.gitignore` 已排除）；
      這兩處可能含裝置識別碼與私人畫面。
- [ ] 確認沒有原廠韌體、APK 反編譯碼或商標素材被加入（清潔室原則，見 README）。
- [ ] 本機先跑一次 CI 同等檢查：

```sh
python3 -m compileall -q tools
python3 tools/xte_protocol.py
node --check web/app.js
node --check web/server.mjs
```

## 2. 建立 GitHub 倉庫（已完成：hypery11/openslidetag，2026-12-30）

- [x] 倉庫名建議 `openslidetag`，公開（Public），不要自動產生 README（本專案已有）。
- [x] 本機初始化並推上：

```sh
git init -b main
git add .
git status   # 逐項確認沒有 captures 私料、大型原始檔或 firmware/ghidra 衍生檔
git commit -m "OpenSlideTag initial public snapshot"
git remote add origin git@github.com:<OWNER>/openslidetag.git
git push -u origin main
```

- [x] 把 README 徽章註解裡的 `OWNER/REPO` 換成實際路徑，啟用動態 CI 徽章。

## 3. 開 GitHub Pages（已完成：https://hypery11.github.io/openslidetag/）

- [x] Settings → Pages → Build and deployment → Source 選 **GitHub Actions**。
- [x] Actions → Deploy web to GitHub Pages → Run workflow（或推一次 `web/` 變更）。
- [x] 開部署給的 https 網址：未連裝置時先按「六色塊」確認預覽正常，
      再用 Android Chrome 或桌機 Chrome 連實機傳一張到可覆寫槽位驗證。

## 4. 社群設定

- [ ] Settings → General → Social preview 上傳 `assets/social-preview.png`（1280×640）。
- [x] About 區塊：填一句話描述、加上 Pages 網址、topics 建議
      `e-ink`、`web-bluetooth`、`esp32`（打樣後）、`findmy-alternative`、`keychain`。
- [x] 開 Issues 與 Discussions；模板已在 `.github/ISSUE_TEMPLATE/`。
- [ ] 在 README 的「目前進度」保持誠實：未取得 Find My / Find Hub 認證就不要宣稱支援。

## 5. 發第一版（已完成：v0.1.0）

- [x] CHANGELOG 把 Unreleased 段落整理成 `v0.1.0`，打 tag 並發 Release。
- [x] Release 附註附上：網頁控制台連結、已知限制、實機驗證範圍（STK01）。
