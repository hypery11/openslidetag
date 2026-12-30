# Hardware

V1 打樣先用開發板驗證，再畫自有 PCB，不要一開始就抄原廠板。
採購與詢價清單見 [bom-v1.md](bom-v1.md)（16 項，價格皆待詢價）。

## 開發驗證組合

- Nordic nRF52840 DK（或同級模組開發板）
- Waveshare 1.54inch e-Paper (E) Spectra 6 面板（240×240，SPI）
- CR2032 電池座、壓電蜂鳴器、輕觸按鈕

接線原則：面板 SPI（SCK/MOSI/CS/DC/RST/BUSY）接 DK 的 SPI，
蜂鳴器接 PWM 腳，按鈕接 GPIO 並啟用內部上拉。確切腳位在 DK 驗證時
填進下表，不要照猜測畫 PCB。

| 信號 | DK 腳位（驗證後填）| 備註 |
|---|---|---|
| EPD SCK/MOSI | （待填）| SPI |
| EPD CS/DC/RST/BUSY | （待填）| GPIO |
| Buzzer PWM | （待填）| 可調音量 |
| Button | （待填）| 雙擊/長按 |

## 自有 PCB 要點

- 4 層板，2.4 GHz 天線淨空區依所選 SoC/模組參考設計，不可鋪銅。
- 面板 FPC 附近留升壓電感/二極體位置（依面板 datasheet 電源規格）。
- 預留 SWD 燒錄點與電池反接保護，量產加 DFU 簽章。
- BOM 見 [../docs/09-bom-manufacturing.md](../docs/09-bom-manufacturing.md)，
  抄原廠尺寸前先完成 03 章的拆機量測回填。
