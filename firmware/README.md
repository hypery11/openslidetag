# OpenSlideTag firmware

[繁體中文](#繁體中文) · [OpenSlideTag](../README.md)

This is a C prototype for our own hardware. You can test the image pipeline, gallery, display driver, finder and application state machine on a computer. A complete, flashable device image is still in development. The [nRF52840 target](target/nrf52840/README.md) uses a fake hardware layer in host tests.

## Host tests

From the repository root on macOS or Linux, use Make, a C11 compiler (GCC or Clang) and Python 3.9 or newer. The tests use Python’s standard library. They run without Zephyr, Pillow, Bluetooth packages or hardware.

```sh
make -C firmware test CC=gcc
```

For a single suite, substitute a target from the table, for example `make -C firmware test-gallery CC=gcc`. Run `make -C firmware clean` to remove generated test artifacts.

| Target | Coverage |
| --- | --- |
| `test-c` | [XTEK](tests/test_xtek.c), gallery, panel, finder and nRF52840 port tests |
| `test-python` | [Byte comparisons](tests/compare_python.py) against [the Python protocol reference](../tools/xte_protocol.py), including compressed images and header fields |
| `test-ble` | [Fragmented XTE streams](tests/test_ble.c), checksums, page order, disconnects and mismatched slots |
| `test-gallery` | [Staged writes and recovery](tests/test_gallery.c) with a temporary host file |
| `test-epd` | [SPI trace](tests/test_epd.c), BUSY polarity, timeouts and I/O errors using a virtual clock |
| `test-finder` | [Advertisement data](tests/test_finder.c), intervals, ID rotation, owner events and ringing |
| `test-app` | [Application events](tests/test_app.c) from Python-generated frames through gallery storage and refresh |
| `test-nrf52840` | [Port behavior](target/nrf52840/host/test_port.c) including GPIO, SPI, flash, timers and random-source errors |

## From BLE bytes to the screen

1. Feed fragments to the [XTE receiver](src/ble_proto.h) in order. Each connection needs its own receiver. Finish the stream on timeout or disconnect to discard incomplete transfers.
2. The [XTEK codec](src/xtek.h) decodes a single frame. At 240 × 240, two four-bit pixels per byte produce 28,800 bytes. A white frame consists of 28,800 copies of `0x11`.
3. The [gallery](src/gallery.h) stages a new frame, checks length and CRC-32, then promotes it into a slot from 0 to 11. The previous image remains readable while the write is in progress. The backends use either a host file or a [flash partition](src/flash_port.h).
4. Bind the [Spectra 6 bus](src/epd_spectra6.h), initialize the panel, display a frame and put the panel to sleep. Keep the frame buffer valid until the blocking refresh call returns.

The [application](src/ost_app.h) processes events sequentially in four states covering idle, reception, refresh and finding. Run it in a worker thread because storage and refresh can block.

## Finder and hardware status

The [finder](src/finder.h) uses OpenSlideTag’s own advertising format. It does not connect to Apple Find My or Google Find Hub. Host tests emit no radio traffic. The board must provide owner authentication, fresh temporary identifiers, radio handling and a buzzer driver.

See the [port and proposed wiring](target/nrf52840/README.md) before working on the board. The detailed [event table](#主流程與事件), [gallery format](#圖庫儲存) and [display sequence](#spectra-6-全刷) below are in Traditional Chinese.

## 繁體中文

[English](#openslidetag-firmware) · [專案首頁](../README.zh-Hant.md)

目前可在主機上測試[主流程](src/ost_app.c)與[自有 BLE 尋物](src/finder.c)。主流程串接 [XTE 收包](src/ble_proto.c)、[XTEK 單圖編解碼](src/xtek.c)、[圖庫](src/gallery.c)與 [Spectra 6 全刷](src/epd_spectra6.c)。圖庫支援主機檔案和 Flash 分區兩種後端。[nRF52840 平台介面與接線說明](target/nrf52840/README.md#繁體中文)附有主機假 HAL。實體硬體與 BLE 堆疊仍待整合，尚無可直接燒錄的完整韌體。

### 主機測試

在專案根目錄執行下列指令。需要 POSIX 主機（macOS 或 Linux）、Make、支援 C11 的 GCC 或 Clang，以及 Python 3.9 以上的標準函式庫。無須安裝 Zephyr、Pillow、BLE 套件或連接裝置。

```sh
make -C firmware test CC=gcc
```

- `test-c` 執行 [XTEK 測試](tests/test_xtek.c)、[圖庫測試](tests/test_gallery.c)、面板、尋物及 nRF52840 平台介面測試。只跑圖庫可用 `make -C firmware test-gallery CC=gcc`，測試會在建置目錄建立獨立的暫存檔並在結束時刪除。
- `make -C firmware test-nrf52840 CC=gcc` 執行[平台介面測試](target/nrf52840/host/test_port.c)，從 D/C 與 SPI 記錄核對命令及整幀資料，並測試 BUSY、時鐘、亂數、Flash 分區與主流程。
- `make -C firmware test-finder CC=gcc` 執行[尋物測試](tests/test_finder.c)，核對完整廣播、間隔、輪替、擁有者連線、靜音和停鈴。
- `make -C firmware test-app CC=gcc` 執行[主流程事件測試](tests/test_app.c)，將 Python 產生的 XTE 幀送入 C 收包器，核對圖庫與面板資料，並測試斷線、逾時及硬體錯誤。
- `make -C firmware test-epd CC=gcc` 只跑[面板測試](tests/test_epd.c)。mock 記錄 SPI 命令、參數、畫面資料和時間，模擬兩種 BUSY 極性、逾時和 I/O 故障。測試使用虛擬時鐘，不需實際等待全刷。
- `make -C firmware test-ble CC=gcc` 透過[測資產生器](tests/xte_vectors.py)直接呼叫 [xte_protocol.py](../tools/xte_protocol.py)。[C 測試](tests/test_ble.c)逐位元組接收 1 頁、4 頁的壓縮圖及 24 頁六色圖，並核對圖庫讀回的畫面。另涵蓋跨幀分片、錯誤校驗和、亂序、斷線及槽號不符。
- `test-python` 用 [Python 對照測試](tests/compare_python.py)載入同一份 C 實作。它直接呼叫 [xte_protocol.py](../tools/xte_protocol.py)，逐位元組比對打包結果、完整 XTEK 與解壓後的畫面，並核對標頭欄位。
- `make -C firmware clean` 移除主機測試的執行檔、共享函式庫和產生的測資標頭。

以 240 × 240 純白圖（每個像素索引為 1）為例，打包後為 28,800 個 `0x11`，位元組總和為 `0x77880`。啟用壓縮後，XTEK 包含 38 位元組標頭和 228 位元組資料，共 266 位元組，標頭中的校驗和為 `0x7AE9`。

### 自有 BLE 尋物

[finder.h](src/finder.h)只定義 OpenSlideTag 自有協定，不接入 Apple Find My 或 Google Find Hub。主機測試不發射無線訊號。板端透過 `finder_port` 提供時鐘、臨時識別碼、廣播設定與蜂鳴器控制。

尋物使用不可連線廣播。每次啟動及輪替時，`next_id` 須提供新的 8 位元組識別碼，`publish` 須同步複製資料、套用間隔，並依 `renew_address` 要求更換私有位址。傳入 `NULL` 表示停播。可連線的傳圖服務、廣播分時、擁有者驗證與識別碼對應由板端及自有 App 處理。測試中的固定序列僅供比對，實機應使用安全亂數來源，不應由序號或 MAC 推算。

| 廣播偏移 | 傳送內容 |
| --- | --- |
| 0–2 | `02 01 04`，BLE Flags |
| 3–4 | `1B 21`，長度 27，類型為 128 位元 UUID 的 Service Data |
| 5–20 | 全部裝置共用的服務 UUID `8f9a0002-4b2e-4c1a-9d3f-6f2a1b0c0001`，小端序 |
| 21–22 | 格式版本 1，接著為附近 0 或遺失 1。模式在廣播中公開。 |
| 23–30 | 臨時識別碼。廣播不含序號、擁有者資訊或裝置名稱。 |

共 31 位元組，欄位類型與長度參照 Zephyr 的[廣播資料類型](https://docs.zephyrproject.org/latest/doxygen/html/assigned__numbers_8h_source.html)與 [GAP 定義](https://docs.zephyrproject.org/latest/doxygen/html/group__bt__gap__defines.html)。附近間隔預設 1,000 ms，遺失時縮至 250 ms。切換模式不重設識別碼。依[第 06 章](../docs/06-findmy-findhub.md)選用 15 分鐘輪替，擁有者連線期間暫停倒數，斷線後從剩餘時間續計。來源失敗、全零或與上一次相同的識別碼會使輪替失敗，驅動要求停播並在後續計時事件重試。若板端停播也失敗，須處理回傳錯誤，不能假定舊廣播已停止。

### 主流程與事件

`ost_app_init(path, &panel, &port)` 開啟圖庫、綁定板端介面並啟動附近廣播。由單一工作執行緒依序呼叫 `ost_app_dispatch()`，透過 `ost_app_state()` 讀取狀態。四態按下列條件切換，背景廣播可與傳圖及刷新並存。

| 狀態 | 事件與行為 |
| --- | --- |
| `OST_APP_IDLE` 待機 | 板端驗證擁有者後送 `OST_EV_OWNER`，`value=1`。連線本身不代表驗證成功。斷線送 0，停止響鈴並丟棄未完成的傳輸。 |
| `OST_APP_RECEIVING` 收圖 | `OST_EV_BLE` 的 `data`、`len` 接受任意 XTE 分片。連續 30 秒無新資料會在計時事件取消收包。只存圖不刷新。 |
| `OST_APP_REFRESHING` 刷屏 | 存圖並顯示時，圖庫晉升成功後讀回一份畫面。下一次 `OST_EV_TICK` 執行初始化、寫幀、全刷與深睡。`OST_EV_NEXT` 切圖，`OST_EV_REFRESH` 重刷目前槽位。面板錯誤不會撤銷已存入的圖。 |
| `OST_APP_FINDING` 尋物 | `OST_EV_LOST` 切換遺失模式，`OST_EV_RING` 請求響鈴 1–30 秒，`OST_EV_STOP_RING` 停鈴，`OST_EV_MUTE` 控制靜音。僅已連線的擁有者可啟動響鈴。收圖、刷屏與響鈴互斥。失物模式下收圖或刷屏完畢會回到尋物狀態。 |

主流程也接受網頁送端的無參數 `0x13` 重刷與 `0x1A` 短響 3 秒。一次輸入多幀時，保留最後一次要求顯示的畫面，後續只存圖不會取代它。接收器與待刷畫面合計約 86 KiB，採靜態配置。

板端需定期送 `OST_EV_TICK`，響鈴截止與識別碼輪替在首次到期的計時事件處理。面板全刷會阻塞，請勿直接在 BLE 回呼或中斷中執行。呼叫 `ost_app_shutdown()` 會停鈴、停播與關閉圖庫。若板端拒絕停止，須保留回呼環境並在排除故障後重試。

### BLE XTE 收包

[收包介面](src/ble_proto.h)依[第 04 章](../docs/04-ble-protocol-reverse.md)解析 XTE 串流。自有 GATT 的 `enum ost_opcode` 另有定義，不能混用。每條連線使用一個 `struct ost_xte_rx`。它包含一幀、完整檔案及解碼畫面的緩衝區，約佔 58 KiB，建議使用靜態儲存空間。

1. 先用 `gallery_open(path)` 或 `gallery_open_flash(&flash)` 開啟圖庫，再呼叫 `ost_xte_rx_init(&rx, on_command, user)`。若只收圖，可將後兩個參數設為 `NULL`。
2. 每次收到資料便呼叫 `ost_xte_rx_feed(&rx, data, len)`。單次可只含一個位元組，也可跨越多個幀。回傳 0 可能表示仍在等待資料。函式會同步寫入圖庫，呼叫端需依序處理，避免在中斷中執行。
3. 斷線或逾時時呼叫 `ost_xte_rx_finish(&rx)`。有殘幀或未確認的圖片時會丟棄並回傳 `-ENODATA`。結束使用圖庫後呼叫 `gallery_close()`。

| 收到的幀 | 通過校驗後的處理 |
| --- | --- |
| 指令 `0x01` | 讀取大端序檔案長度。接受 4、12 或 13 位元組參數，最後一種包含槽號 0–11。重新準備會放棄未完成的傳輸，保留原有圖片。 |
| 資料頁 | 從第 0 頁依序接收，每頁 1–1,211 位元組，總頁數須固定。末頁須湊足宣告長度，再驗證 XTEK 單圖與 240 × 240 尺寸，解碼後等待確認。 |
| 指令 `0x1B` | 檢查 12 位元組參數、模式 1–5 與槽號。動作 1 存圖並選取，動作 2 存圖並保留目前選取的槽位，空圖庫會選取首張圖。其餘動作回傳 `-ENOTSUP`。尚未驅動面板或排程。 |
| 其他指令 | 將 opcode 與參數交給選用的 `on_command` 回呼，由它驗證參數。沒有回呼時回傳 `-ENOTSUP`。 |

指令與頁面的校驗和分別從偏移 6、7 加總到幀尾並取低 8 位元。校驗失敗回傳 `-EBADMSG`。遇到任何收包錯誤時，接收器會捨棄未完成的傳輸與該次呼叫剩下的資料。請從下一個完整幀的開頭重新送入，傳圖須重送 `0x01`。已完成的指令不回滾。此模組只處理收包，尚未整合 GATT 連線與通知回覆。

### 圖片資料流

[xtek.h](src/xtek.h) 的編解碼函式使用呼叫端提供的緩衝區，不動態配置記憶體。各緩衝區不得重疊，寬高各限 1 至 240。格式錯誤或容量不足時回傳 0，保留原有輸出。

| 函式 | 輸入與結果 |
| --- | --- |
| `ost_pack_six_color` | 每像素傳入一個 XT 索引（黑 0、白 1、黃 2、紅 3、藍 5、綠 6）。取低四位元，左像素放高半位元組，每列補零到 4 像素的倍數。 |
| `ost_xtek_build_image` | 將打包好的幀封裝為單圖。啟用壓縮時，分前後兩半做 RLE，壓縮後若超過原始長度就保留原始資料。 |
| `ost_xtek_parse_image` | 驗證完整的單圖檔（類型 1）、大端序標頭、校驗和與資料長度，回傳還原後的幀長。將輸出幀設為 `NULL` 可只驗證檔案並讀取標頭。 |

先用 `gallery_open(path)` 開啟圖庫，再把收到的完整 XTEK 交給下列函式。列補零會讓 239 × 240 和 240 × 240 產生相同的幀長，所以存入前還要檢查尺寸。

```c
#include "gallery.h"
#include "xtek.h"

int import_image(uint8_t slot, const uint8_t *file, size_t len,
                 uint8_t *frame, size_t capacity, uint32_t frame_crc32)
{
    struct ost_xtek_header h;
    if (slot >= OST_MAX_IMAGES || !frame ||
        ost_xtek_parse_image(file, len, &h, frame, capacity) != OST_FRAME_BYTES ||
        !ost_xtek_is_panel_image(&h))
        return -1;
    return gallery_save(slot, frame, frame_crc32);
}
```

範例中的 `frame_crc32` 由圖庫協定的呼叫端提供。XTEK 的 `h.checksum` 是從檔案偏移 12 到結尾的位元組加總，不能代替 CRC32。XTE 傳輸沒有附上畫面的 CRC32，因此接收器驗證並解碼單圖後，使用 `gallery_store_frame()` 在本機計算畫面 CRC32，再交由圖庫寫入及讀回驗證。

### 圖庫儲存

[圖庫介面](src/gallery.h)一次開啟一個圖庫，呼叫端須依序執行操作。`gallery_open(path)` 會在新檔或空檔建立圖庫，既有非空檔若格式不符會拒絕開啟。`gallery_open_flash(&flash)` 使用[分區介面](src/flash_port.h)，只有整個圖庫範圍均為 `FF` 時才建立新索引。回傳型別為 `int` 的函式以 0 表示成功，失敗時回傳負的 `errno` 值。用完呼叫 `gallery_close()`。

| 操作 | 行為 |
| --- | --- |
| `gallery_save(slot, frame, crc32)` | 一次寫入並晉升一幀。槽位 0–11，每幀 28,800 位元組。校驗採原始幀的 CRC-32/ISO-HDLC，與 Python `zlib.crc32(frame)` 相同。 |
| `gallery_stage_begin(slot, crc32)` → `gallery_stage_write(data, len)` → `gallery_promote()` | 可依序追加多個非空片段。只允許一筆上傳，期間可讀舊圖。長度不足回傳 `-ENODATA`，CRC 不符回傳 `-EBADMSG`。取消用 `gallery_abort()`，寫入失敗或晉升嘗試結束後要重新開始。 |
| `gallery_load(slot, out)` | 讀回指定槽位並核對 CRC。空槽回傳 `-ENOENT`，只有成功時才可使用輸出。 |
| `gallery_count()`、`gallery_current()`、`gallery_show_next()` | 晉升後選取新圖。切圖依槽號循環、跳過空槽，重啟保留選取狀態。空圖庫回傳 `GALLERY_NONE` 作為目前槽號。切圖只更改索引，尚未驅動面板。 |
| `gallery_delete(slot)` | 移除槽位對應，若刪除目前圖片則選取下一張。資料區待後續覆寫，刪除不保證清除原始內容。 |

依[第 14 章](../docs/14-firmware-treasures.md)的暫存晉升概念，兩種後端共用 `OSG1` 格式，使用兩頁 4 KiB 的索引和 13 個各 32 KiB 的資料區，共 424 KiB。即使 12 槽全滿，也有一區可寫入新圖。

1. 把新圖寫入未被目前索引引用的區域，完整寫入並同步後，再分段讀回驗證 CRC。
2. 驗證通過才將新對應、目前槽號、世代與索引 CRC 寫到另一頁，並再次同步。檔案後端使用 `fsync`，nRF52840 介面同步擦寫 Flash。若索引擦寫或同步失敗，圖庫會關閉，須重新開啟確認結果。
3. 重開時選取最新的有效索引。尚未晉升的暫存幀不會出現在圖庫。若新索引只寫了一部分而未通過校驗，就沿用上一頁。兩頁都無效時回傳 `-EBADMSG`。

測試用子行程提前退出與模擬檔案損壞驗證復原行為。實體 Flash 的擦寫、耐久度及斷電復原仍需上板測試。

### Spectra 6 全刷

[面板介面](src/epd_spectra6.h)以打樣清單的 Waveshare 1.54 吋 e-Paper (E) 為基準。板端先設定四線 SPI mode 0、MSB 優先，並提供 `struct epd_bus`。`write` 負責片選及 D/C，命令為低、資料為高。板端可依 DMA 上限拆包，須等傳輸完成才回傳。`set_reset` 和 `read_busy` 使用 GPIO 原始電位。`now_ms` 提供 32 位元單調毫秒計數，`delay_ms` 負責等待。

依序呼叫 `epd_bind_bus(&bus)`、`epd_init()`、`epd_display_frame(frame)`、`epd_sleep()`。一次綁定一片面板，呼叫端須序列化操作。顯示函式會阻塞，請在工作執行緒呼叫。`gallery_load()` 成功後可直接傳入讀回的 28,800 位元組，緩衝區須保持有效且內容不變，直到顯示函式回傳。

| 步驟 | 命令與資料 | 行為 |
| --- | --- | --- |
| 初始化 | `E9 01` | RST 拉低 20 ms 再拉高，等待面板就緒。波形已存於晶片 OTP。 |
| 寫幀 | `10` + 28,800 位元組 | 每列 120 位元組，左像素在高四位元。色碼限 0、1、2、3、5、6，無效時在寫入前回傳 `-EINVAL`。 |
| 全刷 | `04` → `12 00` → `02 00` | 開啟面板驅動電源、刷新、關閉驅動電源。每階段都等 BUSY 解除，完成後可再寫幀。 |
| 深睡 | `07 A5` | 重複呼叫不會再送命令，下次傳圖前須重新初始化。 |

**上板前核對 BUSY 極性。** [原廠範例](https://github.com/waveshareteam/1.54inch_e-Paper_E/blob/main/example/ESP32/EPD_1in54e.cpp)以低電位為忙碌，與[規格書註 5-4](https://files.waveshare.com/wiki/1.54inch_e-Paper_E/1.54inch_e-Paper_%28E%29.pdf#page=8)的文字相反。`busy_active_high` 預設為 `false`，若實測高電位為忙碌便設為 `true`。

驅動每 10 ms 輪詢 BUSY，解除後等 20 ms 再確認。一般等待上限為 5 秒，刷新等待為 60 秒。這是驅動的保護設定。[原廠產品說明](https://docs.waveshare.com/1.54inch_e-Paper_E)列出的全刷實測值為 27 秒，建議兩次刷新至少間隔 180 秒，間隔由應用層安排。

逾時回傳 `-ETIMEDOUT`。逾時或 I/O 失敗會停止後續命令，之後寫幀或深睡會回傳 `-EPIPE`。板端應確認供電與腳位狀態，再呼叫 `epd_init()` 復原。此時不能假設面板已關閉驅動電源。`epd_is_busy()` 在傳輸期間、BUSY 有效或 GPIO 讀取失敗時回傳 `true`。

### 開發板驗證

目標平台為 Nordic nRF52840 搭配 Zephyr／nRF Connect SDK。

1. 依[接線與 SDK 對照](target/nrf52840/README.md#繁體中文)建立 Zephyr 應用，核對 SPI、GPIO、BUSY 極性與專用 Flash 分區。裝置建置使用 `OST_FLASH_ONLY`，排除主機假 HAL。
2. 以 `ost_nrf_open()` 準備介面，補上廣播與蜂鳴器回呼，再以 `ost_app_init_flash()` 啟動主流程。接上 GATT 事件並確認板端時鐘、擁有者驗證、私有位址更換及實際停鈴時間。
3. 面板時序依 Waveshare 1.54" (E) 公開範例與 datasheet，不抄原廠韌體。

### 模組介面

| 標頭 | 說明 |
|---|---|
| [src/ble_proto.h](src/ble_proto.h) | 自有 GATT 協定定義與獨立的 XTE 串流收包介面 |
| [src/xtek.h](src/xtek.h) | XTEK 單圖解析、封裝與六色打包 |
| [src/epd_spectra6.h](src/epd_spectra6.h) | Spectra 6 全刷、深睡與 SPI／GPIO 回呼 |
| [src/gallery.h](src/gallery.h) | 12 槽圖庫、分段寫入、CRC 驗證及原子晉升 |
| [src/flash_port.h](src/flash_port.h) | 分區相對讀寫、整頁擦除與同步 |
| [target/nrf52840/port.h](target/nrf52840/port.h) | nRF52840 的 SPI、GPIO、時鐘、亂數及 Flash 介面 |
| [src/finder.h](src/finder.h) | 自有尋物廣播、識別碼輪替與響鈴 |
| [src/ost_app.h](src/ost_app.h) | 四態主流程、計時與擁有者事件 |

產品設計預設換圖與輪播時靜音，僅尋物時響鈴（可在 App 靜音）。
