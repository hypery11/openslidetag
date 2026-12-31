# nRF52840 platform port

[繁體中文](#繁體中文) · [OpenSlideTag](../../../README.md)

The [port](port.c) connects the [firmware modules](../../README.md) to a subset of Zephyr APIs. The [application skeleton](src/main.c) has been checked with host stubs and file-level tests only. A build with nRF Connect SDK, flashing and physical measurements are still pending.

## Host verification

From the repository root, run the following with Make and a C11 compiler.

```sh
make -C firmware test-nrf52840 CC=gcc
```

This target compiles the display driver, gallery and application with `OST_FAKE_HAL` and `OST_FLASH_ONLY`. The [fake HAL](host/fake_hal.h) models just the calls the port uses. Its [RAM-backed flash](host/fake_hal.c) survives a partition reopen until `fake_reset()`.

The [port test](host/test_port.c) reconstructs the display trace from D/C and SPI buffers. It checks the same command order as the [panel test](../../tests/test_epd.c), including a byte-for-byte comparison of the 28,800-byte frame.

| Stage | Command | Data |
| --- | --- | --- |
| Initialize | `E9` | `01` |
| Write frame | `10` | 28,800 bytes |
| Power on | `04` | None |
| Refresh | `12` | `00` |
| Power off | `02` | `00` |
| Deep sleep | `07` | `A5` |

Other checks cover BUSY polarity and timeout, clock wraparound, random-source failures and flash alignment. The test interrupts a 72-byte index write at 17 word boundaries and verifies that the previous image is still readable after reopening.

## Proposed DK connections

This is a starting point for the Waveshare 1.54-inch e-Paper (E) module. Check the board revision and generated `zephyr.dts` against the [DK references](#dk-接線參考) before wiring.

| Signal | DK header | GPIO |
| --- | --- | --- |
| SCK | D13 | P1.15 |
| MOSI | D11 | P1.13 |
| CS | D10 | P1.12 |
| D/C | D9 | P1.11 |
| Reset | D8 | P1.10 |
| BUSY | D7 | P1.08 |

The port uses SPI mode 0, eight bits per word, MSB first and an active-low BUSY default. Use a common ground. Check the [module specifications](https://docs.waveshare.com/1.54inch_e-Paper_E) for supply and logic levels. Never power the module from a GPIO.

## Zephyr integration

Read the [build notes](BUILDING.md) and [API mapping](#對接-nrf-connect-sdk--zephyr) in Traditional Chinese. The [standalone overlay](dk-standalone.overlay) changes the flash layout, including space normally reserved for the bootloader and image slots. Use it only on a dedicated single-image test board that can be repartitioned.

The skeleton opens the port, initializes the flash-backed application and sends periodic tick events. BLE advertising, incoming data and ringing currently log events. The owner authentication flow, radio and buzzer still need integration. Hardware power-loss recovery, endurance, SPI waveforms and supply behavior remain unverified.

## 繁體中文

[English](#nrf52840-platform-port) · [專案首頁](../../../README.zh-Hant.md)

這裡提供 [Zephyr 應用骨架與建置步驟](BUILDING.md)及[平台介面](port.c)。目前只做過主機假 HAL 和檔案檢查，尚未用 nRF Connect SDK 建置、燒錄或量測。

### 主機驗證

在專案根目錄執行下列指令。單獨測試此目標只需要 Make 和支援 C11 的 GCC 或 Clang。

```sh
make -C firmware test-nrf52840 CC=gcc
```

這個目標使用 `OST_FAKE_HAL` 和 `OST_FLASH_ONLY`，編譯正式的 [EPD 驅動](../../src/epd_spectra6.c)、[圖庫](../../src/gallery.c)與[主流程](../../src/ost_app.c)。[假 HAL 標頭](host/fake_hal.h)只宣告用到的 Zephyr API 子集，不代表 SDK 的完整 ABI。[假 HAL 實作](host/fake_hal.c)只在主機使用，重新開啟分區會保留 RAM 內的內容，`fake_reset()` 才會清空。

[測試](host/test_port.c)從 D/C 腳位和 SPI 實際傳入的緩衝區重建命令，與[面板測試](../../tests/test_epd.c)核對相同順序。

| 階段 | 命令 | 資料 |
| --- | --- | --- |
| 初始化 | `E9` | `01` |
| 寫畫面 | `10` | 28,800 位元組，逐位元組比對 |
| 開啟驅動電源 | `04` | 無 |
| 全刷 | `12` | `00` |
| 關閉驅動電源 | `02` | `00` |
| 深睡 | `07` | `A5` |

另驗證 BUSY 高低兩種極性與逾時、時鐘回繞、亂數失敗、Flash 越界與對齊、分片寫入及主流程重開圖庫後刷屏。測試將 72 位元組索引的寫入分別中斷在第 4、8、12 直到第 68 位元組，共 17 處，確認重開後仍可讀取舊圖。若讀取索引時發生錯誤，圖庫直接回傳錯誤，保留分區內容。

### DK 接線參考

以下以 [nRF52840 DK](https://nrfconnectdocs.nordicsemi.com/ncs/latest/zephyr/boards/nordic/nrf52840dk/doc/index.html) 的 `nrf52840dk/nrf52840` 為參考。SPI3 和 Arduino 排針對應依 [Zephyr DK 裝置樹](https://github.com/zephyrproject-rtos/zephyr/blob/main/boards/nordic/nrf52840dk/nrf52840dk_nrf52840.dts)與 [pinctrl](https://github.com/zephyrproject-rtos/zephyr/blob/main/boards/nordic/nrf52840dk/nrf52840dk_nrf52840-pinctrl.dtsi)。D9、D8、D7 是本次建議的 GPIO 分配，尚未實接。請以所用板版次、SDK 及建置產生的 `zephyr.dts` 核對腳位占用。

| Waveshare 1.54 吋 (E) 模組 | DK 排針 | nRF52840 腳位 | 用途 |
| --- | --- | --- | --- |
| CLK / SCK | D13 | P1.15 | `arduino_spi` 的 SCK |
| DIN / MOSI | D11 | P1.13 | 單向寫入，D12 的 MISO 不接面板 |
| CS | D10 | P1.12 | SPI 子節點 `reg = <0>` 使用第一個 `cs-gpios`，低有效 |
| DC | D9 | P1.11 | 低為命令，高為資料 |
| RST | D8 | P1.10 | 輸出初始高，重置時拉低 |
| BUSY | D7 | P1.08 | 輸入，預設低電位忙碌，量測後可改 `busy_active_high` |
| GND | GND | 共地 | 模組與 DK 共用參考地 |
| VCC | 依模組規格供電 | 不接一般 GPIO | 依[原廠模組說明](https://docs.waveshare.com/1.54inch_e-Paper_E)核對供電與 I/O 電位，裸屏另需驅動電路 |

採四線 SPI、mode 0、每字 8 位元、MSB 優先。CS 由 Zephyr SPI 管理。D/C、RST 和 BUSY 都以原始電位存取，只在 `epd_bus.busy_active_high` 選擇 BUSY 極性，避免重複反相。

### 對接 nRF Connect SDK / Zephyr

| 介面 | 使用的 API | 行為 |
| --- | --- | --- |
| `panel.write` | [`spi_is_ready_dt`、`spi_write_dt`](https://nrfconnectdocs.nordicsemi.com/ncs/latest/zephyr/doxygen/html/group__spi__interface.html) | 先設 D/C，再同步傳送一個 `spi_buf_set` |
| `panel.set_reset`、`panel.read_busy` | [`gpio_is_ready_dt`、`gpio_pin_configure_dt`、`gpio_pin_set_raw`、`gpio_pin_get_raw`](https://nrfconnectdocs.nordicsemi.com/ncs/latest/zephyr/doxygen/html/group__gpio__interface.html) | 回傳原始 0/1 或負的錯誤碼 |
| `panel.now_ms`、`finder.now_ms`、`panel.delay_ms` | [`k_uptime_get_32`](https://docs.zephyrproject.org/latest/doxygen/html/group__clock__apis.html)、[`k_msleep`](https://nrfconnectdocs.nordicsemi.com/ncs/latest/zephyr/doxygen/html/group__thread__apis.html) | 使用單調毫秒計數，等待在工作執行緒執行 |
| `ost_nrf_random`、`finder.next_id` | [`sys_csrand_get`](https://nrfconnectdocs.nordicsemi.com/ncs/latest/zephyr/doxygen/html/group__random__api.html) | 失敗會清空輸出並回傳錯誤。主機固定序列只供測試 |
| `flash.read/write/erase` | [`flash_area_open`、`flash_area_read`、`flash_area_write`、`flash_area_erase`、`flash_area_close`](https://nrfconnectdocs.nordicsemi.com/ncs/latest/zephyr/doxygen/html/group__flash__area__api.html) | 分區相對偏移。以 [`flash_get_page_info_by_offs`](https://docs.zephyrproject.org/latest/doxygen/html/group__flash__interface.html) 查頁面時才加上 `fa_off` |

#### Zephyr 應用骨架

1. [建置與燒錄步驟](BUILDING.md)以 nRF Connect SDK 3.2.1 為參照。範例 [DK overlay](dk-standalone.overlay) 須明確指定，會重新配置開機程式和映像槽佔用的空間，只適用於可重新配置的單映像測試板。
2. [入口程式](src/main.c)從 `ost_epd`、[`zephyr,user`](https://docs.zephyrproject.org/latest/build/dts/zephyr-user-node.html) 與 `ost_gallery` 建立 SPI、GPIO 和圖庫設定。`SPI_DT_SPEC_GET` 的第三個參數將額外片選延遲設為 0，`FIXED_PARTITION_ID(ost_gallery)` 取出分區 ID。`epd-busy-gpios` 的旗標決定 `busy_active_high`。
3. `ost_nrf_open()` 成功後，程式填入尋物回呼，再呼叫 `ost_app_init_flash()`。主執行緒定期送出 `OST_EV_TICK`。廣播、收包與蜂鳴器目前只記錄日誌，尚未接上 BLE、擁有者驗證或實體蜂鳴器。

`board` 和 DT 物件使用靜態儲存空間。停止主流程時，先確認 `ost_app_shutdown()` 成功，再呼叫 `ost_nrf_close()`。

#### Flash 寫入邊界

[nRF52840 裝置樹](https://github.com/nrfconnect/sdk-zephyr/blob/main/dts/arm/nordic/nrf52840.dtsi)列出 4 位元組寫入、4 KiB 擦除。開啟時核對分區容量、各頁起點、頁面大小、擦除值和寫入對齊。`ost_nrf_open()` 本身不擦除 Flash。只有圖庫範圍全為 `FF` 才會初始化，無有效索引且仍有資料時拒絕自動格式化。

圖庫先擦除未使用的暫存區，跨分片保留未滿一個字的資料。核對畫面 CRC 後只擦寫另一個索引頁。70 位元組的索引補 `FF` 至 72 位元組，補位不計入原有 CRC。較大分區超出圖庫範圍的尾端不開放讀寫。實體斷電復原、寫入耐久度、SPI 波形與供電仍需上板驗證。
