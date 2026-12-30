# OpenSlideTag V1 打樣採購清單

這裡的 V1 指[第 08 章的第一版自製硬體](../docs/08-openslidetag-v1-spec.md)。[專案路線圖](../ROADMAP.md)把自製板與 NFC 碰觸綁定排在 V2。以下供打樣選料與詢價，尚未通過整機驗證。

**第一批先買一套共用開發板與顯示模組。** 自製 PCB 預選 nRF52840、裸屏和 MSA310。NFC 預設不裝，若要試碰觸綁定，優先評估 NTAG I²C plus。

| 採購階段 | 1 套 | 10 套 | 50 套 |
|---|---:|---:|---:|
| 共用測試設備，每個工作台一組 | 1 組 | 1 組 | 1 組 |
| 每板用量為 1 的主料，各料分別詢價 | 1 件 | 10 件 | 50 件 |
| I²C 外接上拉電阻，需裝時每板兩顆 | 2 顆 | 20 顆 | 100 顆 |
| NFC 選配，標準版不裝 | 0 顆 | 0 顆 | 0 顆 |

用量不含備損，同一位號只選一款。主料與替代料均為**待詢價**，請分開報價。[第 09 章](../docs/09-bom-manufacturing.md)的估算只供抓預算。下表位號供詢價對照，出板前以原理圖為準。

## 共用測試設備

依[硬體驗證順序](README.md)先接 SPI、確認六色與刷新，再測按鍵、指示燈和響鈴。DK 已有按鍵與 LED，桌上測試可沿用。若要驗證實際感測器及蜂鳴器，另取下表 U2、BZ1 各一顆，備妥轉接板與驅動電路。

| 項目／用量 | 原廠及料號 | 關鍵規格與選用理由 | 替代料與換料條件 | 採購管道 | 單價 |
|---|---|---|---|---|---|
| 開發板 ×1 | Nordic [`nRF52840-DK`][dk] | 內建 J-Link，可用 SWD 除錯及燒錄後續自製板 | Seeed [`XIAO nRF52840`][xiao]（`102010448`），重排 GPIO，另備除錯器 | 原廠／代理，開發板 | 待詢價 |
| 顯示模組 ×1 | Waveshare [`35486`][ws]，1.54inch e-Paper Module (E) | Spectra 6 六色，240×240，SPI，含驅動板，方便先驗證時序 | GooDisplay [`GDEH0154E01`][gd] 搭 [`DESPI-E01`][adapter]，兩件配套詢價 | 原廠／模組板 | 待詢價 |

`35486` 模組為 48 × 33 mm，長邊已超過整機 47 mm 目標。桌上使用前核對供電、GPIO 電平和 BUSY 回讀。模組已含面板，同一套測試設備無須另購裸屏。

## 自製 PCB 主控，兩案擇一

[原機韌體分析](../docs/12-firmware-analysis.md)把 STK01 主控定為 OM6626。依 QFN32 封裝先詢 `OM6626B`，原機的完整料號仍待絲印核對。自製板則沿用[現有韌體的開發目標](../firmware/README.md)。

| 每板 | 原廠及訂購料號 | 關鍵規格與選用理由 | 替代方案與換料條件 | 採購管道 | 單價 |
|---|---|---|---|---|---|
| U1 首選 ×1 | Nordic [`nRF52840-QFAA-F-R7`][nrf-order] | [64 MHz Cortex-M4F，256 KB RAM、1 MB Flash][nrf]，QFN48 6 × 6 mm。可延續 DK 上的 Zephyr 開發，圖像緩衝較有餘裕 | `OM6626B`，須重畫板並移植 BLE、燒錄與周邊驅動 | 原廠／授權代理，詢小量剪帶 | 待詢價 |
| U1 備選 ×1 | OnMicro 昂瑞微 [`OM6626B`][om] | 64 MHz Cortex-M4，80 KB SRAM、1 MB 串列 Flash，QFN32 4 × 4 mm。適合對照原機平台，封裝較小 | `nRF52840-QFAA-F-R7`。若選 OM，先取得 SDK、燒錄工具及參考設計 | 原廠／代理，先索樣 | 待詢價 |

兩案都有 BLE 與 SPI，腳位及韌體不相容。[六色圖庫](../docs/05-eink-spectra6.md)只算像素就需 12 × 28,800 = 345,600 B。決定是否加外部 Flash 前，先扣除開機程式、韌體、更新分區與設定區，再檢查可用空間。

## 自製 PCB 的顯示、感測與操作

[機型表](../docs/07-app-reverse.md)對應主板 `T015D004`、面板 `T015E6BA`，可用來核對 1.54 吋、240×240、黑白紅黃綠藍六色。[實機 `AT+GS` 回報](../docs/15-fmna-architecture.md)為 MSA310，`0x13` 是晶片識別值。[韌體中的蜂鳴器與 LED 驅動](../docs/14-firmware-treasures.md)可確認功能，具體型號、燈色與數量依打樣需求選定。

| 每板 | 原廠及料號 | 關鍵規格與選用理由 | 替代料與換料條件 | 採購管道 | 單價 |
|---|---|---|---|---|---|
| EPD1 裸屏 ×1 | Waveshare [`35201`][ws]，1.54inch e-Paper (E) | 1.54 吋 E Ink Spectra 6，240×240，SPI，3.3 V，37.32 × 31.8 × 0.85 mm。符合顯示規格，便於整合入殼 | GooDisplay [`GDEH0154E01`][gd]，重核 FPC、驅動波形及初始化序列 | 原廠／面板代理，指定裸屏 | 待詢價 |
| U2 三軸加速度計 ×1 | MEMSensing [`MSA310`][msa] | I²C，12 位元，量程可達 ±16 g，64 筆 FIFO，[LGA-12][msa-pkg]。與實機同型，可驗證動作喚醒 | [`MSA311`][msa]，原廠未列 FIFO 支援，需重驗暫存器、取樣及中斷 | 原廠／代理 | 待詢價 |
| BZ1 壓電蜂鳴器 ×1 | Murata [`PKMCS0909E4000-R1`][buzzer] | 外部驅動，4 kHz，9 × 9 × 1.9 mm。用 PWM 控制尋物提示音，換圖預設靜音 | [`PKLCS1212E4001-R1`][buzzer]，12 × 12 × 3 mm，重核焊盤及出音孔 | 原廠／代理 | 待詢價 |
| D1 狀態 LED ×1 | Kingbright [`APT1608LSECK/J3-PRV`][red] | 0603 紅光，625 nm，2 mA 測光，120°。低電流短閃指示狀態 | [`APTD1608LSECK/J3-PF`][red-alt]，60° 圓頂，重核透光窗與高度 | 原廠／代理 | 待詢價 |
| R1 限流 ×1 | Panasonic [`ERJ3EKF1001V`][r1] | 0603，1 kΩ ±1%，串接 D1，依板上亮度與實測電流調整 | Yageo [`RC0603FR-071KL`][r1-alt]，同阻值、精度及尺寸 | 代理／貼片廠代料 | 待詢價 |
| R2、R3 上拉 ×2 | Panasonic [`ERJ3EKF4701V`][r2] | 0603，4.7 kΩ ±1%，I²C 的 SDA、SCL 各一顆，依上升時間調整 | Yageo [`RC0603FR-074K7L`][r2-alt]，模組已有上拉時先核對並聯值 | 代理／貼片廠代料 | 待詢價 |
| SW1 按鍵 ×1 | Omron [`B3U-1000P`][switch] | 頂按式，厚 1.6 mm，無定位柱。單鍵支援喚醒、切圖與配對 | [`B3U-1000P-B`][switch]，有定位柱，PCB 需開孔 | 原廠／代理 | 待詢價 |

## 自製 PCB 供電

| 每板 | 原廠及料號 | 關鍵規格與選用理由 | 替代料與換料條件 | 採購管道 | 單價 |
|---|---|---|---|---|---|
| BT1 電池 ×1 | Panasonic Energy [`CR2032`][cell] | 一次鋰電池，3 V，標稱 225 mAh，直徑 20 mm、厚 3.2 mm。符合可換電池設計 | Energizer [`CR2032`][cell-alt]，重測刷新與響鈴時的壓降 | 原廠／電池代理，指定無焊腳版本 | 待詢價 |
| BH1 電池座 ×1 | Keystone [`3034`][holder]（散裝） | 20 mm SMT 金屬電池夾，支援 2032，方便更換。依圖面設計 PCB 接點 | 卷帶用 [`3034TR`][holder]。若改 Harwin [`S8421-45R`][holder-alt]，重核焊盤及 5.30 mm 板上高度 | 原廠／代理 | 待詢價 |
| U3 穩壓 ×0 或 1 | TI [`TPS63900DSKR`][power] | 1.8–5.5 V 輸入，可設 3.3 V，具輸入限流。用於驗證電池電壓下降時的面板供電 | TI [`TPS63802DLAR`][power-alt]，焊盤與限流方式不同，須重選電感及電容 | 原廠／代理，先索樣 | 待詢價 |

CR2032 的標稱 3 V 無法保證裸屏所需的 3.3 V。先用限流電源測全刷、BLE 傳輸與響鈴的峰值及壓降，再定穩壓方案。U3 只供低壓電源，面板高壓驅動另依原廠電路設計。[一次電池不可充電或直接焊接][battery-safety]，並採用[需工具開啟的電池蓋][cell-alt]。

## NFC 選配，試裝時兩案擇一

[STK01 的三種讀取器測試](../docs/03-hardware-reverse.md)均未收到 NFC 回應。共用韌體有 FM11NT082C 驅動，仍無法確認零售板是否焊裝或啟用。標準版每板用量為 0，只有 NFC 試驗板才裝下列其中一顆。

| 試驗板用量 | 原廠及訂購料號 | 關鍵規格與選用理由 | 替代方案與換料條件 | 採購管道 | 單價 |
|---|---|---|---|---|---|
| U4 首選 ×1 | NXP NTAG I2C plus [`NT3H2111W0FHKH`][ntag] | 13.56 MHz，Type 2 Tag，I²C，1K 版，64 B SRAM，XQFN8。可先用原廠評估板 [`OM5569-NT322E`][ntkit] 驗證 NDEF | `FM11NT082C-NTCI-SO-T-G`，需改焊盤、控制腳及驅動 | 原廠／授權代理，詢小量剪帶 | 待詢價 |
| U4 備選 ×1 | 上海復旦微電子 [`FM11NT082C-NTCI-SO-T-G`][fm-sku] | [13.56 MHz，Type 2 Tag，I²C，888 B，SOP8][fm]。適合對照原機韌體的 FM11 流程，也便於手焊 | `NT3H2111W0FHKH`，需重核記憶體配置與場偵測腳 | 原廠／代理，指定 SOP8 | 待詢價 |

兩案都需設計 13.56 MHz 線圈與匹配電路。裝入電池及外殼後再調諧，治具須設定 RF 啟用狀態、寫入並回讀 NDEF，最後用手機驗證碰觸綁定及取消。

## 詢價與下單前核對

- [ ] 請供應商分列樣品、10 套、50 套的完整料號、封裝、單價、幣別、稅運、最小訂購量、交期與報價有效期。小量確認能否剪帶，替代料須另列。
- [ ] 請面板供應商附當批規格書、FPC 圖面、連接器建議料號、升壓參考電路與示例程式。核對接點方向、腳距、腳序、色碼與 BUSY 時序後再開板。
- [ ] 對照[自製板要點](README.md)，確認主控時鐘、去耦、天線匹配、蜂鳴器驅動、電池反接保護、SWD 測點與整機堆疊。這些配套料及 PCB、外殼須等圖面確認後另行詢價。

[dk]: https://docs.nordicsemi.com/r/bundle/ug_nrf52840_dk/page/ug/dk/intro.html
[xiao]: https://wiki.seeedstudio.com/XIAO_BLE/
[ws]: https://docs.waveshare.com/1.54inch_e-Paper_E
[gd]: https://www.good-display.com/product/983.html
[adapter]: https://www.good-display.com/product/1087.html
[nrf-order]: https://docs.nordicsemi.com/r/bundle/ps_nrf52840/page/ordering_info.html
[nrf]: https://docs.nordicsemi.com/r/bundle/ps_nrf52840/page/keyfeatures_html5.html
[om]: https://www.onmicro.com.cn/WirelessConnectivitySoC-BLE/406.html
[msa]: https://en.memsensing.com/product/177.html
[msa-pkg]: https://offer-product.oss-cn-beijing.aliyuncs.com/product/offer/attachment/2212650339882/file/subPdf_289861_167029_20220714-155924325.pdf
[buzzer]: https://www.murata.com/~/media/webrenewal/products/sound/sounder/flyer/vppt-buzj332-d.ashx?la=en-gb
[red]: https://www.kingbrightusa.com/images/catalog/spec/apt1608lseck-j3-prv.pdf
[red-alt]: https://www.kingbrightusa.com/product.asp?catalog_name=LED&product_id=APTD1608LSECK%2FJ3-PF
[r1]: https://na.industrial.panasonic.com/products/resistors/smd-chip-resistors/series/57494/model/66384
[r1-alt]: https://www.lcsc.com/product-detail/C22548.html
[r2]: https://na.industrial.panasonic.com/products/resistors/smd-chip-resistors/chip-resistors/series/57494/model/66765
[r2-alt]: https://www.lcsc.com/product-detail/C99782.html
[switch]: https://omronfs.omron.com/en_US/ecb/products/pdf/en-b3u.pdf
[cell]: https://energy.panasonic.com/tw/business/products/lithium/coin-cr-standard/models/CR2032
[cell-alt]: https://energizer.com/wp-content/uploads/2025/01/cr2032.pdf
[holder]: https://www.keystone-europe.com/wp-content/uploads/2025/08/battery-clips-contacts-holders.pdf#page=11
[holder-alt]: https://www.harwin.com/products/S8421-45R
[power]: https://www.ti.com/product/TPS63900/part-details/TPS63900DSKR
[power-alt]: https://www.ti.com/lit/ds/symlink/tps63802.pdf
[battery-safety]: https://industrial.panasonic.com/cdbs/www-data/pdf/AAA4000/AAA4000COL13.pdf
[ntag]: https://www.nxp.com/docs/en/data-sheet/NT3H2111_2211.pdf
[ntkit]: https://www.nxp.com/products/rfid-nfc/nfc-hf/connected-nfc-tags/ntag-ic-iplus-i-explorer-kit:OM5569-NT322E
[fm-sku]: https://jlcpcb.com/partdetail/FUDANMICRO-FM11NT082C_NTCI_SO_TG/C5376015
[fm]: https://www.fmsh.com/2ac114a8-ce2d-aa9d-cef4-ad3919eeb513/
