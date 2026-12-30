#include "fake_hal.h"
#include "port.h"
#include "gallery.h"

#include <errno.h>
#include <string.h>

enum { DC = 11, RESET = 10, BUSY = 8, AREA_ID = 7 };
static const struct device gpio1 = {true}, spi3 = {true}, nvm = {true};
static const struct spi_dt_spec spi = {&spi3};
static const struct gpio_dt_spec dc = {&gpio1, DC}, rst = {&gpio1, RESET}, busy = {&gpio1, BUSY};
const struct ost_nrf_config fake_config = {
    .spi = &spi, .dc = &dc, .reset = &rst, .busy = &busy, .gallery_area_id = AREA_ID,
};

struct fake_hal fake;
static bool dc_high, reset_high;
static gpio_flags_t mode[32];
/* Nonzero base and an extra, inaccessible page catch offset mistakes. */
static uint8_t storage[GALLERY_FLASH_BYTES + OST_FLASH_PAGE_BYTES];
static struct flash_area area = {
    .fa_dev = &nvm, .fa_off = 3 * OST_FLASH_PAGE_BYTES, .fa_size = sizeof storage,
};

void fake_reset(void)
{
    fake = (struct fake_hal){.alignment = 4, .page_size = 4096, .area_size = sizeof storage};
    dc_high = reset_high = false;
    memset(mode, 0, sizeof mode);
    memset(storage, 0xff, sizeof storage);
}

bool spi_is_ready_dt(const struct spi_dt_spec *spec)
{
    return spec->bus && spec->bus->ready;
}

int spi_write_dt(const struct spi_dt_spec *spec, const struct spi_buf_set *tx)
{
    if (fake.spi_error) return fake.spi_error;
    if (!spi_is_ready_dt(spec) || !reset_high || fake.stuck_busy || fake.busy_ms) return -EBUSY;
    if (!tx || !tx->buffers || !tx->count) return -EINVAL;
    ++fake.spi_calls;
    for (size_t i = 0; i < tx->count; ++i) {
        const struct spi_buf *part = &tx->buffers[i];
        if (!part->buf || !part->len) return -EINVAL;
        if (!dc_high) {
            if (part->len != 1) return -EPROTO;
            if (fake.commands == sizeof fake.log / sizeof fake.log[0]) return -ENOSPC;
            fake.log[fake.commands++] = (struct fake_command){
                .opcode = *(const uint8_t *)part->buf, .offset = fake.used,
            };
        } else {
            if (!fake.commands) return -EPROTO;
            if (part->len > sizeof fake.bytes - fake.used) return -ENOSPC;
            memcpy(fake.bytes + fake.used, part->buf, part->len);
            fake.used += part->len;
            fake.log[fake.commands - 1].len += part->len;
        }
    }
    return 0;
}

bool gpio_is_ready_dt(const struct gpio_dt_spec *spec)
{
    return spec->port && spec->port->ready && spec->pin < 32;
}

int gpio_pin_configure_dt(const struct gpio_dt_spec *spec, gpio_flags_t flags)
{
    if (fake.gpio_error) return fake.gpio_error;
    if (!gpio_is_ready_dt(spec) || spec->port != &gpio1) return -EINVAL;
    mode[spec->pin] = flags;
    if (spec->pin == RESET) reset_high = flags == GPIO_OUTPUT_HIGH;
    if (spec->pin == DC) dc_high = flags == GPIO_OUTPUT_HIGH;
    return 0;
}

int gpio_pin_set_raw(const struct device *port, gpio_pin_t pin, int value)
{
    if (fake.gpio_error) return fake.gpio_error;
    if (port != &gpio1 || pin >= 32 ||
        (mode[pin] != GPIO_OUTPUT_LOW && mode[pin] != GPIO_OUTPUT_HIGH))
        return -EINVAL;
    if (pin == RESET) {
        if (!reset_high && value) ++fake.resets;
        reset_high = value != 0;
    } else if (pin == DC) {
        dc_high = value != 0;
    } else {
        return -EINVAL;
    }
    return 0;
}

int gpio_pin_get_raw(const struct device *port, gpio_pin_t pin)
{
    if (fake.gpio_error) return fake.gpio_error;
    if (port != &gpio1 || pin != BUSY || mode[pin] != GPIO_INPUT) return -EINVAL;
    bool asserted = fake.stuck_busy || fake.busy_ms != 0;
    return asserted == fake.busy_active_high;
}

uint32_t k_uptime_get_32(void)
{
    return fake.now;
}

int32_t k_msleep(int32_t ms)
{
    if (ms > 0) {
        fake.now += (uint32_t)ms;
        fake.busy_ms = (uint32_t)ms < fake.busy_ms ? fake.busy_ms - (uint32_t)ms : 0;
    }
    return 0;
}

int sys_csrand_get(void *dst, size_t len)
{
    /* Deterministic test sequence. Never used in a Zephyr build. */
    if (fake.random_error) return fake.random_error;
    for (size_t i = 0; i < len; ++i) ((uint8_t *)dst)[i] = ++fake.random_seed;
    return 0;
}

int flash_area_open(uint8_t id, const struct flash_area **out)
{
    if (id != AREA_ID) return -ENOENT;
    if (fake.opened) return -EBUSY;
    area.fa_size = fake.area_size;
    fake.opened = true;
    *out = &area;
    return 0;
}

void flash_area_close(const struct flash_area *a)
{
    if (a == &area) fake.opened = false;
}

bool flash_area_device_is_ready(const struct flash_area *a)
{
    return fake.opened && a == &area && a->fa_dev->ready;
}

uint32_t flash_area_align(const struct flash_area *a)
{
    return a == &area ? fake.alignment : 0;
}

uint8_t flash_area_erased_val(const struct flash_area *a)
{
    return a == &area ? UINT8_MAX : 0;
}

int flash_get_page_info_by_offs(const struct device *dev, off_t off, struct flash_pages_info *page)
{
    if (dev != &nvm || off < area.fa_off || (size_t)(off - area.fa_off) >= area.fa_size)
        return -EINVAL;
    page->start_offset = off - off % (off_t)OST_FLASH_PAGE_BYTES;
    page->size = fake.page_size;
    return 0;
}

static int check(const struct flash_area *a, off_t off, size_t len, size_t unit)
{
    if (!flash_area_device_is_ready(a)) return -ENODEV;
    if (off < 0 || a->fa_size > sizeof storage ||
        (size_t)off > a->fa_size || len > a->fa_size - (size_t)off)
        return -ERANGE;
    if ((size_t)off % unit || len % unit) return -EINVAL;
    return fake.flash_error;
}

int flash_area_read(const struct flash_area *a, off_t off, void *dst, size_t len)
{
    int rc = check(a, off, len, 1);
    if (rc) return rc;
    rc = fake.next_read_error;
    fake.next_read_error = 0;
    if (!rc) memcpy(dst, storage + off, len);
    return rc;
}

int flash_area_write(const struct flash_area *a, off_t off, const void *src, size_t len)
{
    int rc = check(a, off, len, 4);
    if (rc) return rc;
    if ((uintptr_t)src % 4) return -EINVAL;
    uint8_t *dst = storage + off;
    const uint8_t *bytes = src;
    for (size_t i = 0; i < len; ++i)
        if ((bytes[i] & dst[i]) != bytes[i]) return -EIO; /* erase before 0 -> 1 */
    if (fake.tear_after && fake.tear_after < len) {
        memcpy(dst, src, fake.tear_after);
        fake.tear_after = 0;
        return -EIO;
    }
    memcpy(dst, src, len);
    ++fake.writes;
    return 0;
}

int flash_area_erase(const struct flash_area *a, off_t off, size_t len)
{
    int rc = check(a, off, len, 4096);
    if (rc) return rc;
    memset(storage + off, 0xff, len);
    ++fake.erases;
    return 0;
}
