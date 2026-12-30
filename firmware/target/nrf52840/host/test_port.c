#include "fake_hal.h"
#include "port.h"
#include "gallery.h"
#include "ost_app.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do {                                                    \
    if (!(expr)) {                                                         \
        fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #expr);  \
        exit(EXIT_FAILURE);                                                \
    }                                                                      \
} while (0)

static struct ost_nrf_port port;
static uint8_t frame[OST_FRAME_BYTES];

static void test_open_errors(void)
{
    struct ost_nrf_config config = fake_config;
    const struct device down = {false};
    const struct spi_dt_spec spi = {&down};
    const struct gpio_dt_spec pin = {&down, 0};
    CHECK(ost_nrf_open(NULL, &config) == -EINVAL);
    CHECK(ost_nrf_open(&port, NULL) == -EINVAL);
    config.spi = &spi;
    CHECK(ost_nrf_open(&port, &config) == -ENODEV);
    config = fake_config;
    config.busy = &pin;
    CHECK(ost_nrf_open(&port, &config) == -ENODEV);
    config = fake_config;
    ++config.gallery_area_id;
    CHECK(ost_nrf_open(&port, &config) == -ENOENT);
    size_t actual_size = fake.area_size;
    fake.area_size = GALLERY_FLASH_BYTES - 1;
    CHECK(ost_nrf_open(&port, &fake_config) == -ENOSPC && !fake.opened);
    fake.area_size = actual_size;
    fake.page_size = 2048;
    CHECK(ost_nrf_open(&port, &fake_config) == -ENOTSUP && !fake.opened);
    fake.page_size = 4096;
    fake.alignment = 8;
    CHECK(ost_nrf_open(&port, &fake_config) == -ENOTSUP && !fake.opened);
    fake.alignment = 4;
    fake.gpio_error = -EIO;
    CHECK(ost_nrf_open(&port, &fake_config) == -EIO && !fake.opened);
    fake.gpio_error = 0;
    CHECK(!port.area && !fake.writes && !fake.erases);
}

static void test_time_and_random(void)
{
    uint8_t id[FINDER_ID_BYTES];
    CHECK(ost_nrf_open(&port, &fake_config) == -EBUSY);
    fake.now = UINT32_MAX - 7;
    port.panel.delay_ms(port.panel.ctx, 10);
    CHECK(port.panel.now_ms(port.panel.ctx) == 2 && port.finder.now_ms(NULL) == 2);
    port.panel.delay_ms(port.panel.ctx, UINT32_MAX);
    CHECK(port.panel.now_ms(port.panel.ctx) == 1);
    CHECK(port.finder.next_id(NULL, id) == 0);
    for (size_t i = 0; i < sizeof id; ++i) CHECK(id[i] == i + 1);
    fake.random_error = -EIO;
    CHECK(port.finder.next_id(NULL, id) == -EIO);
    for (size_t i = 0; i < sizeof id; ++i) CHECK(id[i] == 0);
    fake.random_error = 0;
    CHECK(ost_nrf_random(NULL, 1) == -EINVAL && ost_nrf_random(NULL, 0) == 0);
}

static void test_panel_errors(void)
{
    CHECK(epd_bind_bus(&port.panel) == 0);
    CHECK(port.panel.write(port.panel.ctx, false, NULL, 1) == -EINVAL);
    CHECK(port.panel.write(port.panel.ctx, true, frame, 0) == -EINVAL);
    fake.gpio_error = -EIO;
    CHECK(port.panel.write(port.panel.ctx, false, frame, 1) == -EIO);
    CHECK(epd_init() == -EIO && fake.spi_calls == 0);
    fake.gpio_error = 0;
    fake.stuck_busy = true;
    CHECK(epd_is_busy());
    uint32_t before = fake.now;
    CHECK(epd_init() == -ETIMEDOUT && fake.now - before == EPD_READY_TIMEOUT_MS + 40);
    CHECK(!fake.spi_calls);
    fake.stuck_busy = false;
    fake.spi_error = -EIO;
    CHECK(epd_init() == -EIO && !fake.commands);
    fake.spi_error = 0;
    fake.resets = 0;
}

static void make_frame(void)
{
    static const uint8_t colors[] = {0x01, 0x23, 0x56};
    for (size_t i = 0; i < sizeof frame; ++i) frame[i] = colors[i % 3];
}

static void test_panel(void)
{
    CHECK(epd_bind_bus(&port.panel) == 0);
    fake.busy_ms = 100;
    uint32_t start = fake.now;
    CHECK(epd_init() == 0);
    CHECK(fake.now - start >= 100);
    CHECK(epd_display_frame(frame) == 0);
    CHECK(epd_sleep() == 0);

    /* Match tests/test_epd.c at the SPI boundary, including D/C and data. */
    const uint8_t commands[] = {0xe9, 0x10, 0x04, 0x12, 0x02, 0x07};
    const uint8_t params[] = {0x01, 0, 0, 0x00, 0x00, 0xa5};
    const size_t lengths[] = {1, 28800, 0, 1, 1, 1};
    CHECK(fake.commands == sizeof commands && fake.used == 28804);
    for (size_t i = 0; i < sizeof commands; ++i) {
        const struct fake_command *entry = &fake.log[i];
        CHECK(entry->opcode == commands[i] && entry->len == lengths[i]);
        if (entry->len == 1) CHECK(fake.bytes[entry->offset] == params[i]);
        if (i == 1) CHECK(!memcmp(fake.bytes + entry->offset, frame, sizeof frame));
    }
    CHECK(fake.resets == 1 && fake.spi_calls == 11);
}

static void test_flash(void)
{
    struct ost_flash_port *f = &port.flash;
    CHECK(f->size == 424u * 1024u && fake.erases == 0 && fake.writes == 0);
    uint32_t word = 0;
    CHECK(f->read(f->ctx, 0, NULL, 1) == -EINVAL);
    CHECK(f->write(f->ctx, 0, NULL, 4) == -EINVAL);
    CHECK(f->read(f->ctx, f->size, NULL, 0) == 0);
    CHECK(f->write(f->ctx, f->size, NULL, 0) == 0);
    CHECK(f->erase(f->ctx, f->size, 0) == 0);
    CHECK(f->read(f->ctx, f->size, &word, 1) == -ERANGE);
    CHECK(f->write(f->ctx, SIZE_MAX - 3, &word, 4) == -ERANGE);
    CHECK(f->read(f->ctx, 0, &word, SIZE_MAX) == -ERANGE);
    CHECK(f->write(f->ctx, 1, &word, 4) == -EINVAL);
    CHECK(f->write(f->ctx, 0, &word, 3) == -EINVAL);
    CHECK(f->erase(f->ctx, 4, 4096) == -EINVAL);
    CHECK(f->erase(f->ctx, 0, 4) == -EINVAL);
    CHECK(f->erase(f->ctx, f->size, 4096) == -ERANGE);
    CHECK(f->read(f->ctx, 0, &word, 4) == 0 && word == UINT32_MAX);
    uint32_t source[66];
    uint8_t dest[260];
    memset(source, 0x5a, sizeof source);
    CHECK(f->write(f->ctx, 0, (uint8_t *)source + 1, sizeof dest) == 0);
    CHECK(f->read(f->ctx, 0, dest, sizeof dest) == 0);
    CHECK(!memcmp(dest, source, sizeof dest) && fake.writes == 2);
    CHECK(f->erase(f->ctx, 0, 4096) == 0);
    word = 0;
    CHECK(f->write(f->ctx, 0, &word, 4) == 0);
    word = UINT32_MAX;
    CHECK(f->write(f->ctx, 0, &word, 4) == -EIO);
    CHECK(gallery_open_flash(f) == -EBADMSG && fake.erases == 1);
    CHECK(f->erase(f->ctx, 0, 4096) == 0);
    CHECK(f->read(f->ctx, 0, &word, 4) == 0 && word == UINT32_MAX);
    /* Erased indexes alone do not imply the partition is unused. */
    word = 0;
    CHECK(f->write(f->ctx, f->size - 4, &word, 4) == 0);
    CHECK(gallery_open_flash(f) == -EBADMSG && fake.erases == 2);
    CHECK(f->erase(f->ctx, f->size - 4096, 4096) == 0);
    fake.flash_error = -EIO;
    CHECK(f->read(f->ctx, 0, &word, 4) == -EIO);
    CHECK(f->write(f->ctx, 0, &word, 4) == -EIO);
    CHECK(f->erase(f->ctx, 0, 4096) == -EIO);
    fake.flash_error = 0;
    /* A transient read failure is not permission to initialize a blank area. */
    unsigned writes = fake.writes, erases = fake.erases;
    fake.next_read_error = -EBADMSG;
    CHECK(gallery_open_flash(f) == -EBADMSG);
    CHECK(fake.writes == writes && fake.erases == erases);
}

static void test_gallery(void)
{
    static uint8_t readback[OST_FRAME_BYTES];
    CHECK(gallery_open_flash(&port.flash) == 0 && gallery_count() == 0);
    CHECK(gallery_stage_begin(4, UINT32_C(0x7bfd5c2c)) == 0);
    CHECK(gallery_stage_write(frame, 1) == 0);
    CHECK(gallery_stage_write(frame + 1, 2) == 0);
    CHECK(gallery_stage_write(frame + 3, 246) == 0);
    CHECK(gallery_stage_write(frame + 249, sizeof frame - 249) == 0);
    CHECK(gallery_promote() == 0);
    CHECK(gallery_load(4, readback) == 0 && !memcmp(frame, readback, sizeof frame));
    CHECK(gallery_stage_begin(4, 0) == 0);
    CHECK(gallery_stage_write(frame, 123) == 0);
    gallery_close(); /* interrupted before promotion */
    CHECK(gallery_open_flash(&port.flash) == 0 && gallery_current() == 4);
    CHECK(gallery_load(4, readback) == 0 && !memcmp(frame, readback, sizeof frame));
    CHECK(gallery_save(4, frame, 0) == -EBADMSG);
    CHECK(gallery_save(4, frame, UINT32_C(0x7bfd5c2c)) == 0);

    /* Interrupt the 72-byte inactive index at each internal word boundary. */
    for (size_t cut = 4; cut < 72; cut += 4) {
        memset(readback, 0x11, sizeof readback);
        CHECK(gallery_stage_begin(4, UINT32_C(0x775b27d9)) == 0);
        CHECK(gallery_stage_write(readback, sizeof readback) == 0);
        fake.tear_after = cut;
        CHECK(gallery_promote() == -EIO && fake.tear_after == 0);
        CHECK(gallery_current() == GALLERY_NONE);
        CHECK(gallery_open_flash(&port.flash) == 0);
        CHECK(gallery_load(4, readback) == 0 && !memcmp(frame, readback, sizeof frame));
    }
    /* All 12 slots are usable and a spare remains for replacement. */
    for (uint8_t i = 0; i < OST_MAX_IMAGES; ++i)
        CHECK(gallery_store_frame(i, frame, false) == 0);
    CHECK(gallery_count() == 12 && gallery_current() == 4);
    CHECK(gallery_store_frame(4, frame, true) == 0);
    gallery_close();
}

static bool advertising;

static int publish(void *ctx, const struct finder_advertisement *ad, bool renew)
{
    CHECK(ctx == &advertising);
    if (ad) {
        CHECK(renew && ad->interval_ms == FINDER_NEARBY_MS);
        for (size_t i = 0; i < FINDER_ID_BYTES; ++i)
            CHECK(ad->data[23 + i] == i + 1);
    }
    advertising = ad != NULL;
    return 0;
}

static int silent(void *ctx, bool on)
{
    CHECK(ctx == &advertising && !on);
    return 0;
}

static void test_app(void)
{
    /* Reopen the same partition with an active-high BUSY panel. */
    ost_nrf_close(&port);
    struct ost_nrf_config config = fake_config;
    config.busy_active_high = true;
    fake.busy_active_high = true;
    CHECK(!fake.opened && ost_nrf_open(&port, &config) == 0);
    fake.commands = fake.used = 0;
    fake.random_seed = 0;
    port.finder.ctx = &advertising;
    port.finder.publish = publish;
    port.finder.buzzer = silent;
    CHECK(ost_app_init_flash(&port.flash, &port.panel, &port.finder) == 0);
    CHECK(ost_app_init_flash(&port.flash, &port.panel, &port.finder) == -EBUSY);
    CHECK(advertising && gallery_current() == 4);
    CHECK(ost_app_dispatch((struct ost_event){.type = OST_EV_REFRESH}) == 0);
    fake.busy_ms = 100;
    CHECK(ost_app_dispatch((struct ost_event){.type = OST_EV_TICK}) == 0);
    CHECK(fake.commands == 6 && fake.log[1].len == 28800);
    CHECK(!memcmp(fake.bytes + fake.log[1].offset, frame, sizeof frame));
    CHECK(ost_app_shutdown() == 0 && !advertising);
}

int main(void)
{
    fake_reset();
    make_frame();
    test_open_errors();
    CHECK(ost_nrf_open(&port, &fake_config) == 0);
    test_time_and_random();
    test_panel_errors();
    test_panel();
    test_flash();
    test_gallery();
    test_app();
    struct ost_flash_port closed = port.flash;
    struct epd_bus panel = port.panel;
    ost_nrf_close(&port);
    CHECK(closed.read(closed.ctx, 0, frame, 1) == -ENODEV);
    CHECK(panel.write(panel.ctx, true, frame, 1) == -ENODEV);
    CHECK(panel.set_reset(panel.ctx, false) == -ENODEV);
    CHECK(panel.read_busy(panel.ctx) == -ENODEV);
    ost_nrf_close(&port);
    CHECK(!fake.opened);
    puts("nRF52840 host stub: EPD sequence + 28,800 bytes, BUSY, time, RNG, flash and app OK");
    return 0;
}
