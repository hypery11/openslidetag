/* The same adapter is compiled against a deliberately small host HAL or
 * the Zephyr headers. The host target does not depend on Nordic's SDK. */
#include "port.h"
#include "gallery.h"

#ifdef OST_FAKE_HAL
#include "host/fake_hal.h"
#else
#include <zephyr/drivers/flash.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/kernel.h>
#include <zephyr/random/random.h>
#include <zephyr/storage/flash_map.h>
#endif

#include <errno.h>
#include <string.h>

static int panel_write(void *ctx, bool data, const uint8_t *bytes, size_t len)
{
    const struct ost_nrf_port *p = ctx;
    const struct gpio_dt_spec *dc = p->config.dc;
    if (!dc) return -ENODEV;
    if (!bytes || !len) return -EINVAL;
    int rc = gpio_pin_set_raw(dc->port, dc->pin, data);
    if (rc) return rc;
    /* SPI's shared RX/TX structure uses void * even for transmit buffers. */
    struct spi_buf buf = {.buf = (void *)bytes, .len = len};
    const struct spi_buf_set tx = {.buffers = &buf, .count = 1};
    return spi_write_dt(p->config.spi, &tx);
}

static int panel_reset(void *ctx, bool high)
{
    const struct ost_nrf_port *p = ctx;
    const struct gpio_dt_spec *rst = p->config.reset;
    if (!rst) return -ENODEV;
    return gpio_pin_set_raw(rst->port, rst->pin, high);
}

static int panel_busy(void *ctx)
{
    const struct ost_nrf_port *p = ctx;
    const struct gpio_dt_spec *busy = p->config.busy;
    if (!busy) return -ENODEV;
    return gpio_pin_get_raw(busy->port, busy->pin);
}

static uint32_t now_ms(void *ctx)
{
    (void)ctx;
    return k_uptime_get_32();
}

static void delay_ms(void *ctx, uint32_t ms)
{
    (void)ctx;
    while (ms) {
        int32_t part = ms > INT32_MAX ? INT32_MAX : (int32_t)ms;
        ms -= (uint32_t)part;
        /* An explicit wakeup can return the time still to sleep. */
        while (part > 0) part = k_msleep(part);
    }
}

int ost_nrf_random(uint8_t *dst, size_t len)
{
    if (!len) return 0;
    if (!dst) return -EINVAL;
    int rc = sys_csrand_get(dst, len);
    if (rc) memset(dst, 0, len);
    return rc;
}

static int next_id(void *ctx, uint8_t out[FINDER_ID_BYTES])
{
    (void)ctx;
    return ost_nrf_random(out, FINDER_ID_BYTES);
}

/* Only expose the gallery range, even on a larger dedicated partition. */
static int bounds(const struct ost_nrf_port *p, size_t off, size_t len, size_t unit)
{
    if (!p->area) return -ENODEV;
    if (off > GALLERY_FLASH_BYTES || len > GALLERY_FLASH_BYTES - off) return -ERANGE;
    if (off % unit || len % unit) return -EINVAL;
    return 0;
}

static int read_flash(void *ctx, size_t off, void *dst, size_t len)
{
    const struct ost_nrf_port *p = ctx;
    int rc = bounds(p, off, len, 1);
    if (rc || !len) return rc;
    if (!dst) return -EINVAL;
    return flash_area_read(p->area, (off_t)off, dst, len);
}

static int write_flash(void *ctx, size_t off, const void *src, size_t len)
{
    const struct ost_nrf_port *p = ctx;
    int rc = bounds(p, off, len, OST_FLASH_WORD_BYTES);
    if (rc || !len) return rc;
    if (!src) return -EINVAL;
    if ((uintptr_t)src % OST_FLASH_WORD_BYTES == 0)
        return flash_area_write(p->area, (off_t)off, src, len);

    /* Fragments can start on any byte. Keep the NVMC source word-aligned. */
    uint32_t words[64];
    const uint8_t *bytes = src;
    while (len) {
        size_t n = len < sizeof words ? len : sizeof words;
        memcpy(words, bytes, n);
        rc = flash_area_write(p->area, (off_t)off, words, n);
        if (rc) return rc;
        off += n;
        bytes += n;
        len -= n;
    }
    return 0;
}

static int erase_flash(void *ctx, size_t off, size_t len)
{
    const struct ost_nrf_port *p = ctx;
    int rc = bounds(p, off, len, OST_FLASH_PAGE_BYTES);
    if (rc || !len) return rc;
    return flash_area_erase(p->area, (off_t)off, len);
}

static int check_partition(const struct flash_area *area)
{
    if (!flash_area_device_is_ready(area)) return -ENODEV;
    if (area->fa_size < GALLERY_FLASH_BYTES) return -ENOSPC;
    if (area->fa_off < 0 || area->fa_off > (off_t)(INT32_MAX - GALLERY_FLASH_BYTES) ||
        flash_area_align(area) != OST_FLASH_WORD_BYTES ||
        flash_area_erased_val(area) != UINT8_MAX)
        return -ENOTSUP;
    for (size_t n = 0; n < GALLERY_FLASH_BYTES; n += OST_FLASH_PAGE_BYTES) {
        struct flash_pages_info page;
        /* page info is device-relative. flash_area_* operations are not. */
        off_t off = area->fa_off + (off_t)n;
        int rc = flash_get_page_info_by_offs(area->fa_dev, off, &page);
        if (rc) return rc;
        if (page.start_offset != off || page.size != OST_FLASH_PAGE_BYTES)
            return -ENOTSUP;
    }
    return 0;
}

int ost_nrf_open(struct ost_nrf_port *p, const struct ost_nrf_config *c)
{
    if (!p || !c || !c->spi || !c->dc || !c->reset || !c->busy) return -EINVAL;
    if (p->area) return -EBUSY;
    if (!spi_is_ready_dt(c->spi) || !gpio_is_ready_dt(c->dc) ||
        !gpio_is_ready_dt(c->reset) || !gpio_is_ready_dt(c->busy))
        return -ENODEV;

    const struct flash_area *area;
    int rc = flash_area_open(c->gallery_area_id, &area);
    if (rc) return rc;
    rc = check_partition(area);
    if (!rc) rc = gpio_pin_configure_dt(c->dc, GPIO_OUTPUT_LOW);
    if (!rc) rc = gpio_pin_configure_dt(c->reset, GPIO_OUTPUT_HIGH);
    if (!rc) rc = gpio_pin_configure_dt(c->busy, GPIO_INPUT);
    if (rc) {
        flash_area_close(area);
        return rc;
    }

    *p = (struct ost_nrf_port){
        .config = *c, .area = area,
        .panel = {
            .ctx = p, .write = panel_write, .set_reset = panel_reset,
            .read_busy = panel_busy, .now_ms = now_ms, .delay_ms = delay_ms,
            .busy_active_high = c->busy_active_high,
        },
        .finder = {.now_ms = now_ms, .next_id = next_id},
        .flash = {
            .ctx = p, .size = GALLERY_FLASH_BYTES, .read = read_flash,
            .write = write_flash, .erase = erase_flash,
        },
    };
    return 0;
}

void ost_nrf_close(struct ost_nrf_port *p)
{
    if (!p || !p->area) return;
    flash_area_close(p->area);
    *p = (struct ost_nrf_port){0};
}
