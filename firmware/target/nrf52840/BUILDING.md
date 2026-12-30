# OpenSlideTag 的 Zephyr 應用骨架

**目前只做過檔案與主機假 HAL 檢查。** 尚未在 nRF Connect SDK 執行 `west build` 或 `west flash`，也未驗證實體電路。以下以 [nRF Connect SDK 3.2.1 的 Zephyr 版本](https://github.com/nrfconnect/sdk-nrf/blob/v3.2.1/west.yml)和 [nRF52840 DK](https://docs.zephyrproject.org/latest/boards/nordic/nrf52840dk/doc/index.html) 為參照。

## 先確認開發板可以使用這份分區表

[dk-standalone.overlay](dk-standalone.overlay) 僅供可重新配置的單映像測試板，須在建置時明確指定。它取代[原有的 MCUboot、slot0 和 slot1](https://github.com/nrfconnect/sdk-zephyr/blob/ncs-v3.2.1/dts/vendor/nordic/nrf52840_partition.dtsi)，讓應用從位址 0 開始。既有開機程式、DFU 映像或資料需要保留時，請先另行規劃分區，勿直接燒錄此範例。

| 內部 Flash | 起點 | 大小 | 用途 |
| --- | --- | --- | --- |
| `ost_image` | `0x00000` | 568 KiB | `zephyr,code-partition` 指向此處 |
| `ost_gallery` | `0x8E000` | 424 KiB | 圖庫專用，兩頁索引與 13 個圖塊 |
| `storage_partition` | `0xF8000` | 32 KiB | 沿用 DK 原分區，圖庫不存取 |

保留分區定義不能保證燒錄工具會保留資料。首次啟動時，若圖庫範圍全為 `FF`，`ost_app_init_flash()` 會寫入初始索引。無有效索引但已有資料時會拒絕自動格式化。請先查明分區內容，不要用整片擦除處理開啟失敗。

依[接線表](README.md#dk-接線參考)核對 D10 片選、D9 資料／命令、D8 重置、D7 BUSY 及供電。範例 SPI 上限設為 1 MHz，BUSY 預設低有效。若量測結果不同，在 overlay 調整 `spi-max-frequency` 或 `epd-busy-gpios` 的旗標。驅動從原始電位判斷忙碌狀態。

## 用 SDK 建置

1. 在已安裝配套工具鏈的 nRF Connect SDK 終端機進入專案根目錄。確認 `ZEPHYR_BASE` 指向這份 SDK 的 `zephyr` 目錄，`west topdir` 能找到對應工作區。
2. 在同一個 shell 執行下列指令。`-p always` 會清理指定的建置目錄，請留給此範例專用。

```sh
APP="$PWD/firmware/target/nrf52840"
BUILD="$PWD/firmware/.build/zephyr-dk"
west --version
west topdir
west build --sysbuild -p always -b nrf52840dk/nrf52840 -d "$BUILD" "$APP" -- \
  -DDTC_OVERLAY_FILE=dk-standalone.overlay
```

[sysbuild.conf](sysbuild.conf) 關閉 [Nordic Partition Manager](https://github.com/nrfconnect/sdk-nrf/blob/v3.2.1/sysbuild/Kconfig.sysbuild) 和 MCUboot，讓此範例只使用 DTS 固定分區。[prj.conf](prj.conf) 啟用 SPI、GPIO、Flash、硬體熵與 UART 日誌。[CMakeLists.txt](CMakeLists.txt) 以 `OST_FLASH_ONLY` 編入 `port.c` 和共用韌體模組，排除 POSIX 儲存後端及 `host/`。若使用其他 SDK 版本，先核對 [SPI 巨集](https://github.com/nrfconnect/sdk-zephyr/blob/ncs-v3.2.1/include/zephyr/drivers/spi.h)、[Flash 分區巨集](https://github.com/nrfconnect/sdk-zephyr/blob/ncs-v3.2.1/include/zephyr/storage/flash_map.h)及該版的 sysbuild 選項。

### 燒錄前檢查

建置過程若出現未知 Kconfig 選項、缺少節點或分區檢查錯誤，先停止。確認已套用[指定的 overlay](https://docs.zephyrproject.org/latest/build/dts/howtos.html#set-devicetree-overlays) 和[本地 SPI binding](dts/bindings/display/waveshare,epd-1in54e.yaml)。可用下列指令定位輸出。

```sh
find "$BUILD" \( -name zephyr.dts -o -name .config -o -name zephyr.map \) -print
west flash -d "$BUILD" --context
```

- 在應用的 `zephyr.dts` 對照上表、`ost_epd`、片選和 `zephyr,user` 的三組 GPIO。確認沒有其他分區或周邊占用同一範圍。
- 在 sysbuild 設定確認 Partition Manager 和 MCUboot 均未啟用。在應用的 `.config` 確認 `CONFIG_USE_DT_CODE_PARTITION=y`、`CONFIG_FLASH_LOAD_OFFSET=0`、`CONFIG_FLASH_LOAD_SIZE=0x8e000` 及 `CONFIG_CSPRNG_ENABLED=y`，並確認未使用測試亂數。
- 在 `zephyr.map` 確認應用的 Flash 範圍止於 `0x8E000` 之前，靜態資料和執行緒堆疊可容納於 RAM。核對 runner、目標板和擦除設定。

## 燒錄與觀察

只連接已確認可覆寫的測試板，使用 DK 的除錯 USB 介面。上述檢查都通過後，依 [west 燒錄說明](https://docs.zephyrproject.org/latest/develop/west/build-flash-debug.html#flashing-west-flash)使用同一個 sysbuild 目錄。

```sh
west flash -d "$BUILD"
```

在 DK 的 UART 主控台依 `zephyr.dts` 設定觀察日誌。預期可看見 `BLE ADV stub` 和 `BLE RX stub`。若出現 `Port open failed` 或 `Application init failed`，依回傳碼核對 SPI、GPIO、分區與亂數來源。

## 目前能做什麼

- [入口程式](src/main.c)開啟平台介面，綁定圖庫和面板，在主執行緒每次等待 100 ms 後派送 `OST_EV_TICK`。啟動時不自動刷屏。輪替遇到暫時性亂數錯誤時先停播，下一次計時事件再試。若計時事件回傳 `-ENODEV`，程式會嘗試停止主流程，成功後關閉平台介面。
- BLE 廣播只記錄間隔和是否要求更新位址，不記錄臨時識別碼。收包只在啟動時記錄停用狀態。`CONFIG_BT=n`，沒有無線發射、GATT、擁有者驗證或模擬登入。蜂鳴器只記錄開關請求。
- 未來接上 GATT 時，須先驗證擁有者，再從同一工作執行緒派送 `OST_EV_OWNER` 和 `OST_EV_BLE`。佇列須保存分片副本，斷線時送出 `OST_EV_OWNER` 的值 0。避免在 BLE 回呼中直接擦寫 Flash 或刷屏。
- 在沒有 SDK 的主機上，可從專案根目錄執行 `make -C firmware test-nrf52840 CC=gcc`。這會用假 HAL 測試平台、主流程和 EPD 命令，未涵蓋 Zephyr 的 Kconfig、裝置樹生成、連結、燒錄或板上時序。
