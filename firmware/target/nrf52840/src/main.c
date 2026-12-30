/* Single-threaded Zephyr entry point. No radio, GATT or buzzer driver yet. */
#include <errno.h>

#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/sys/util.h>

#include "gallery.h"
#include "ost_app.h"
#include "port.h"

LOG_MODULE_REGISTER(ost_main);

#define PANEL DT_NODELABEL(ost_epd)
#define PINS DT_PATH(zephyr_user)
#define GALLERY DT_NODELABEL(ost_gallery)
#define STORAGE DT_NODELABEL(storage_partition)
#define GALLERY_END (DT_REG_ADDR(GALLERY) + DT_REG_SIZE(GALLERY))

#if !DT_NODE_HAS_STATUS(PANEL, okay) || !DT_NODE_HAS_STATUS(GALLERY, okay)
#error "Provide the ost_epd and ost_gallery nodes. See BUILDING.md for the opt-in DK overlay."
#endif
#if defined(CONFIG_PARTITION_MANAGER_ENABLED) || defined(CONFIG_BOOTLOADER_MCUBOOT)
#error "This single-image example requires fixed DTS partitions without MCUboot."
#endif
#if !defined(CONFIG_CSPRNG_ENABLED) || defined(CONFIG_TEST_CSPRNG_GENERATOR)
#error "The finder requires a hardware-backed random source."
#endif

BUILD_ASSERT(DT_SAME_NODE(DT_GPARENT(GALLERY), DT_CHOSEN(zephyr_flash)),
             "The gallery must be in the internal flash map");
BUILD_ASSERT(DT_REG_SIZE(GALLERY) >= GALLERY_FLASH_BYTES, "Gallery needs 424 KiB");
BUILD_ASSERT(DT_REG_ADDR(GALLERY) % OST_FLASH_PAGE_BYTES == 0, "Unaligned gallery");
BUILD_ASSERT(GALLERY_END <= DT_REG_SIZE(DT_CHOSEN(zephyr_flash)), "Gallery outside flash");
#if DT_NODE_HAS_STATUS(STORAGE, okay)
BUILD_ASSERT(!DT_SAME_NODE(DT_GPARENT(STORAGE), DT_GPARENT(GALLERY)) ||
             GALLERY_END <= DT_REG_ADDR(STORAGE) ||
             DT_REG_ADDR(STORAGE) + DT_REG_SIZE(STORAGE) <= DT_REG_ADDR(GALLERY),
             "Gallery overlaps the storage partition");
#endif
BUILD_ASSERT(CONFIG_FLASH_LOAD_SIZE > 0 &&
             CONFIG_FLASH_LOAD_OFFSET + CONFIG_FLASH_LOAD_SIZE <= DT_REG_ADDR(GALLERY),
             "The application must be linked below the gallery");

static const struct spi_dt_spec epd_spi =
    SPI_DT_SPEC_GET(PANEL, SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB, 0);
static const struct gpio_dt_spec epd_dc = GPIO_DT_SPEC_GET(PINS, epd_dc_gpios);
static const struct gpio_dt_spec epd_reset = GPIO_DT_SPEC_GET(PINS, epd_reset_gpios);
static const struct gpio_dt_spec epd_busy = GPIO_DT_SPEC_GET(PINS, epd_busy_gpios);
static const struct ost_nrf_config config = {
    .spi = &epd_spi,
    .dc = &epd_dc,
    .reset = &epd_reset,
    .busy = &epd_busy,
    /* The port reads the raw electrical level. Apply the DT polarity once. */
    .busy_active_high = (DT_GPIO_FLAGS(PINS, epd_busy_gpios) & GPIO_ACTIVE_LOW) == 0,
    .gallery_area_id = FIXED_PARTITION_ID(ost_gallery),
};
static struct ost_nrf_port board;

static int publish_stub(void *ctx, const struct finder_advertisement *ad, bool renew)
{
    (void)ctx;
    if (ad) {
        LOG_INF("BLE ADV stub, interval %u ms, renew %u",
                (unsigned)ad->interval_ms, (unsigned)renew);
    } else {
        LOG_INF("BLE ADV stub stopped");
    }
    return 0;
}

static int buzzer_stub(void *ctx, bool enabled)
{
    (void)ctx;
    LOG_INF("Buzzer stub, enabled %u", (unsigned)enabled);
    return 0;
}

int main(void)
{
    int rc = ost_nrf_open(&board, &config);
    if (rc) {
        LOG_ERR("Port open failed (%d)", rc);
        return rc;
    }

    board.finder.ctx = &board;
    board.finder.publish = publish_stub;
    board.finder.buzzer = buzzer_stub;
    rc = ost_app_init_flash(&board.flash, &board.panel, &board.finder);
    if (rc) {
        LOG_ERR("Application init failed (%d)", rc);
        ost_nrf_close(&board);
        return rc;
    }

    /* Future GATT callbacks must queue owned copies for this thread.
     * Only a verified owner may trigger OST_EV_OWNER followed by OST_EV_BLE. */
    LOG_INF("BLE RX stub, GATT disabled, no owner session");
    int last_error = 0;
    for (;;) {
        k_msleep(100);
        rc = ost_app_dispatch((struct ost_event){.type = OST_EV_TICK});
        if (rc == -ENODEV) break;
        /* Finder retries a failed rotation on the next tick. Avoid logging
         * the same failure ten times a second or replaying the old ID. */
        if (rc && rc != last_error) LOG_WRN("Application tick error (%d)", rc);
        last_error = rc;
    }

    LOG_ERR("Application tick failed (%d)", rc);
    int stop = ost_app_shutdown();
    if (stop) {
        /* Keep the static callback context alive if a future driver cannot stop. */
        LOG_ERR("Shutdown failed (%d), port retained", stop);
        return stop;
    }
    ost_nrf_close(&board);
    return rc;
}
