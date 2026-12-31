# 21 OpenSlideTag 發布文案草稿

以下是英文草稿，框外為編輯備註。投稿前由實際參與的作者核對第一人稱敘述。產品名一律為 OpenSlideTag。「your KODAK SlideTag (STK01)」指讀者持有的相容裝置。需要操作說明時可附上[英文教學](https://hypery11.github.io/openslidetag/kodak-slidetag.html)、[繁中教學](https://hypery11.github.io/openslidetag/kodak-slidetag-zh-hant.html)或[免實機模擬器](https://hypery11.github.io/openslidetag/?lang=en&demo=1)。

## 1. Show HN

**僅供作者整理素材。** [HN 社群規範](https://news.ycombinator.com/newsguidelines.html)禁止張貼 AI 生成或編修的文字。請作者根據親身經驗自行從頭寫標題、首則留言及後續回覆，勿直接貼用本節。依 [Show HN 指引](https://news.ycombinator.com/showhn.html)，連結直接指向可操作的工作室。

### 標題參考

```text
Show HN: OpenSlideTag – Send photos to your KODAK SlideTag over Web Bluetooth
```

### 提交網址

https://hypery11.github.io/openslidetag/

### 內文參考（作者首則留言）

```text
OpenSlideTag is a Web Bluetooth console that works with your KODAK SlideTag (STK01). You can crop a photo, reduce it to six colors and write it to the keychain from a browser tab. There's no companion app to install or account to create.

You can try it without a tag. Pick “Fuji sunrise,” toggle Dithering and watch the page count change. To try writing a slide, choose Connect device → Try simulator. The simulator keeps the slides in memory and never touches Bluetooth.

The reverse engineering started with static analysis of the Android app and tests on a tag we own. We wrote up the wire format and used those notes for a clean-room-style implementation in Python and JavaScript. The repo includes our code and observations. It doesn't redistribute the vendor's firmware or decompiled app source.

It's surprisingly easy to benchmark a failed transfer. With 244-byte chunks spaced 3 or 5 ms apart, the sender finished in under a second, but we got no acknowledgment from the tag. At 8 ms, sending 28,838 bytes took 1.07 seconds and the tag acknowledged the transfer. That's one run on one tag. The e-paper refresh takes roughly another 30 seconds.

For a real write, use a browser with Web Bluetooth and pick a slot you can overwrite. The browser can't read back the photos already on the tag.

How would you test whether a faster write schedule holds up across different Bluetooth adapters? I'd be especially interested in ways to spot a dropped page before the final acknowledgment.

Source and protocol notes
https://github.com/hypery11/openslidetag
https://github.com/hypery11/openslidetag/blob/main/docs/04-ble-protocol-reverse.md

Transfer measurements
https://github.com/hypery11/openslidetag/blob/main/ROADMAP.md
```

## 2. Product Hunt

產品名稱用 **OpenSlideTag**，產品網址填 [線上工作室](https://hypery11.github.io/openslidetag/)。依 [欄位規格](https://help.producthunt.com/en/articles/17834537-4-build-your-product-page)及[推廣指引](https://help.producthunt.com/en/articles/17734384-5-how-to-promote-your-launch-and-what-to-avoid)，以試用回饋為主。

### Tagline

```text
Send photos to your KODAK SlideTag from a browser
```

### Description

```text
OpenSlideTag is a free, independent photo editor for your KODAK SlideTag (STK01) e-paper keychain. Crop photos and preview them in six colors right in your browser. Send them over Web Bluetooth or try the simulator without a tag. No app, account or cloud upload needed.
```

### Maker 第一則留言

```text
Hi Product Hunt! I work on OpenSlideTag.

Which part of a favorite photo survives when you have just six colors and 240 pixels across? With a pet portrait, a small change in the crop can be the difference between seeing the whiskers and losing them in the background.

Try “Cat in bloom.” Open the comparison view and drag the slider across the cat's whiskers. Close the comparison, then toggle Dithering. Save your favorite version as a PNG or choose Connect device → Try simulator to put it on a virtual keychain.

If you have a compatible tag, you can use Web Bluetooth to send your own pictures to any of 12 slots. Pick one you're happy to overwrite. The browser can't read back existing photos, so a blank thumbnail doesn't mean the slot is empty.

I'd love to hear where the preview surprised you. What detail would you want to preserve in your own photo?

The source and hardware test notes are here
https://github.com/hypery11/openslidetag
```

## 3. X / Twitter

串文共五則。第一則可單獨閱讀，轉貼時保留傳輸與刷新兩段時間。[X 字數計算規則](https://docs.x.com/fundamentals/counting-characters)將每個網址計為 23 個字元。

### 1/5

```text
1/5 About 1 second to send a photo to a KODAK SlideTag over Bluetooth. About 30 seconds more for the e-paper to refresh.

In one OpenSlideTag test on a single tag, 28,838 bytes took 1.07 s of BLE transfer time. The tag acknowledged the transfer.

https://github.com/hypery11/openslidetag/blob/main/ROADMAP.md
```

### 2/5

```text
2/5 OpenSlideTag is open source and works with your KODAK SlideTag (STK01). Crop a photo in your browser and see what survives in six colors. No app or account needed.

A real write needs Web Bluetooth. You can try the simulator on its own.

https://hypery11.github.io/openslidetag/kodak-slidetag.html
```

### 3/5

```text
3/5 The fastest runs were failures. At 3 ms and 5 ms between writes, the sender finished in under a second. The tag never acknowledged either run.

At 8 ms we got an acknowledgment. That's why we check for a reply before calling a transfer successful.
```

### 4/5

```text
4/5 Here's a separate browser test. Pick "Fuji sunrise" and toggle Dithering.

A (off) — white sky, 9 transfer pages.
B (on) — golden sky, 24 transfer pages.

Same 240 x 240 pixels. Dithering breaks up solid areas that would otherwise compress well.
```

### 5/5

```text
5/5 Look at the reflection on the water. The same six colors give you sharp stripes in A and a softer glow in B.

Which version would you carry on your keys? Reply with A or B and the detail that made you choose it.

https://hypery11.github.io/openslidetag/?lang=en&demo=1
```

## 4. Reddit · r/eink

依 [r/eink 版規](https://www.reddit.com/r/eink/about/rules/)保留作者身分與 AI 協助說明。由能持續回覆技術問題的作者發文。若涉及贊助，先取得版主同意。建議配兩張同尺寸的瀏覽器預覽，分別標明「Preview · Dithering off」與「Preview · Dithering on」。

### 標題

```text
White sky or golden dots? Comparing two six-color previews for my KODAK SlideTag
```

### 內文

```text
I work on OpenSlideTag, an open-source browser editor that works with your KODAK SlideTag (STK01). I'm trying to decide when dithering helps at keychain size. I used an AI assistant to run this browser comparison and help draft the post.

The test image is “Fuji sunrise,” one of the built-in samples. Here’s what the encoder produced in Chrome with the same crop and palette.

- A. Dithering off — white sky, 10,276 bytes, 9 transfer pages
- B. Dithering on — golden sky, 28,838 bytes, 24 transfer pages

A page here is a chunk of the image file the tag receives. Either version fits in one photo slot. The numbers above are for the encoded XTEK files. Both pictures are browser previews, so there's no physical panel measurement in this comparison.

The raw frame packs two pixels per byte. At 240 × 240 that comes to 28,800 bytes, plus a 38-byte header. The encoder tries run-length compression and keeps it if it fits within the raw size. On this image, dithering broke up enough runs that the raw frame won.

You can reproduce it without a tag. Open the studio, select “Fuji sunrise,” switch Dithering off and on, and use Save PNG for each version. The preview approximates the colors. The actual pigments and ambient light can change the result.

https://hypery11.github.io/openslidetag/

If you've worked with small color panels, what happens to the speckling in a sky like this at arm's length? I'd especially like to hear whether you prefer the same version on the panel as you do on your monitor.

Encoder for anyone interested in the packing or compression
https://github.com/hypery11/openslidetag/blob/main/web/protocol.js
```

## 發布前核對（不隨文貼出）

X 第 4 則及 Reddit 可按下列順序附圖。兩張都由工作室直接匯出，尺寸為 240 × 240。圖說的數字指傳輸用的 XTEK 檔案大小，PNG 大小另計。

| A · Preview · Dithering off | B · Preview · Dithering on |
|---|---|
| ![關閉抖色，白色天空、紅日與藍色富士山](../web/guide/fuji-dither-off.png) | ![開啟抖色，金色點陣天空、紅日與藍色富士山](../web/guide/fuji-dither-on.png) |
| 10,276 bytes · 9 pages | 28,838 bytes · 24 pages |

- **速度**　[單次紀錄](../ROADMAP.md)使用一台裝置、28,838 bytes、24 頁、244 B 分片、8 ms 間隔。1.07 秒只計 BLE 資料傳輸，另有成功回應。電子紙刷新約 30 秒。不要寫成平均值、保證速度或一秒刷完。
- **圖像**　2026-12-31 在[公開工作室](https://hypery11.github.io/openslidetag/)用 Chrome 159 對「富士日出」做瀏覽器比較。數字來自 [frameFor](../web/display.js) 產生的檔案與 [pageFrames](../web/protocol.js) 切頁，未連硬體。與速度測試為兩次獨立實驗。換瀏覽器或樣張後先重測。
- **技術邊界**　[協定筆記](04-ble-protocol-reverse.md)記載 Android 應用程式靜態分析，[測試紀錄](11-test-plan.md)列出實機範圍。乾淨室式實作指依協定筆記重寫，並未主張經過正式隔離流程或獨立稽核。操作限制見[工作室說明](../web/README.md)。
- **配圖**　使用範例或有權分享的圖片。保留模擬畫面標示，裁掉裝置名稱、活動紀錄和個人資料。實拍若有縮時，請在畫面上標出實際刷新耗時。
