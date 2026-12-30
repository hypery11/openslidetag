#define _POSIX_C_SOURCE 200809L
#include "ost_app.h"
#include "gallery.h"
#include "xte_vectors.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CHECK(expr) do {                                                    \
    if (!(expr)) {                                                         \
        fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #expr);  \
        exit(EXIT_FAILURE);                                                \
    }                                                                      \
} while (0)

static char path[] = "app-test-XXXXXX";
static struct {
    uint32_t now;
    uint8_t id, command, pixels[OST_FRAME_BYTES];
    size_t used;
    unsigned refreshes, sleeps;
    int id_error, reset_error, stop_error, sound_error;
    bool sound, advertising, stuck;
    struct finder_advertisement last;
} board;

static uint32_t now_ms(void *ctx)
{
    CHECK(ctx == &board);
    return board.now;
}

static int next_id(void *ctx, uint8_t *out)
{
    CHECK(ctx == &board);
    if (board.id_error) return board.id_error;
    memset(out, ++board.id, FINDER_ID_BYTES);
    return 0;
}

static int publish(void *ctx, const struct finder_advertisement *ad, bool renew)
{
    CHECK(ctx == &board);
    if (!ad && board.stop_error) return board.stop_error;
    board.advertising = ad != NULL;
    if (ad) {
        if (renew) CHECK(ad->data[23] != board.last.data[23]);
        board.last = *ad;
    }
    return 0;
}

static int sound(void *ctx, bool on)
{
    CHECK(ctx == &board);
    if (board.sound_error) return board.sound_error;
    board.sound = on;
    return 0;
}

static const struct finder_port port = {
    .ctx = &board, .now_ms = now_ms, .next_id = next_id, .publish = publish, .buzzer = sound,
};

static int write_spi(void *ctx, bool data, const uint8_t *p, size_t len)
{
    CHECK(ctx == &board && !board.sound && ost_app_state() == OST_APP_REFRESHING);
    CHECK(ost_app_dispatch((struct ost_event){.type = OST_EV_TICK}) == -EBUSY);
    CHECK(ost_app_shutdown() == -EBUSY);
    if (!data) {
        CHECK(len == 1);
        board.command = *p;
        if (*p == 0x10) board.used = 0;
        if (*p == 0x12) ++board.refreshes;
        if (*p == 0x07) ++board.sleeps;
    } else if (board.command == 0x10) {
        CHECK(len <= sizeof board.pixels - board.used);
        memcpy(board.pixels + board.used, p, len);
        board.used += len;
    }
    return 0;
}

static int reset(void *ctx, bool high)
{
    CHECK(ctx == &board);
    if (board.reset_error) return board.reset_error;
    if (high) board.command = 0;
    return 0;
}

static int read_busy(void *ctx)
{
    CHECK(ctx == &board);
    return !(board.stuck && board.command == 0x12);
}

static void delay(void *ctx, uint32_t ms)
{
    CHECK(ctx == &board);
    board.now += ms;
}

static const struct epd_bus panel = {
    .ctx = &board, .write = write_spi, .set_reset = reset,
    .read_busy = read_busy, .now_ms = now_ms, .delay_ms = delay,
};

static int event(enum ost_event_type type, uint8_t value)
{
    return ost_app_dispatch((struct ost_event){.type = type, .value = value});
}

static int feed(const uint8_t *bytes, size_t len)
{
    return ost_app_dispatch((struct ost_event){.type = OST_EV_BLE, .data = bytes, .len = len});
}

#define FEED(vector) feed((vector), sizeof (vector))

static void cleanup(void)
{
    ost_app_shutdown();
    remove(path);
}

static void test_startup(void)
{
    CHECK(ost_app_state() == OST_APP_IDLE && event(OST_EV_TICK, 0) == -ENODEV);
    CHECK(ost_app_init(NULL, &panel, &port) == -EINVAL);
    CHECK(ost_app_init(path, NULL, &port) == -EINVAL);
    CHECK(ost_app_init(path, &panel, NULL) == -EINVAL);
    board.id_error = -EAGAIN;
    CHECK(ost_app_init(path, &panel, &port) == -EAGAIN && !board.advertising);
    board.id_error = 0;
    CHECK(ost_app_init(path, &panel, &port) == 0);
    CHECK(ost_app_init(path, &panel, &port) == -EBUSY);
    CHECK(event(OST_EV_OWNER, 2) == -EINVAL && event(OST_EV_LOST, 2) == -EINVAL);
    CHECK(event(OST_EV_MUTE, 2) == -EINVAL && event((enum ost_event_type)99, 0) == -EINVAL);
    CHECK(event(OST_EV_REFRESH, 0) == -ENOENT && event(OST_EV_NEXT, 0) == -ENOENT);
}

static void test_upload(void)
{
    CHECK(ost_app_state() == OST_APP_IDLE && board.advertising);
    CHECK(board.last.interval_ms == 1000 && board.last.data[22] == 0);
    CHECK(FEED(white_prepare) == -EACCES);
    CHECK(event(OST_EV_OWNER, 1) == 0);
    CHECK(feed(NULL, 0) == 0 && FEED(brush) == -ENOTSUP);
    CHECK(FEED(ring_with_arg) == -ENOTSUP && FEED(refresh_with_arg) == -ENOTSUP);
    CHECK(!board.sound && ost_app_state() == OST_APP_IDLE);
    CHECK(feed(white_prepare, 1) == 0 && ost_app_state() == OST_APP_RECEIVING);
    CHECK(feed(white_prepare + 1, sizeof white_prepare - 1) == 0);
    CHECK(FEED(white_page) == 0 && ost_app_state() == OST_APP_RECEIVING);
    CHECK(FEED(ring_request) == -EBUSY && event(OST_EV_NEXT, 0) == -EBUSY);
    CHECK(event(OST_EV_RING, 3) == -EBUSY && !board.sound);
    CHECK(board.refreshes == 0 && gallery_count() == 0);
    CHECK(FEED(confirm4) == 0 && ost_app_state() == OST_APP_REFRESHING);
    CHECK(event(OST_EV_RING, 1) == -EBUSY && event(OST_EV_REFRESH, 0) == -EBUSY);
    CHECK(gallery_current() == 4 && board.refreshes == 0);
    CHECK(FEED(white_prepare) == -EBUSY);
    CHECK(event(OST_EV_TICK, 0) == 0 && ost_app_state() == OST_APP_IDLE);
    CHECK(board.refreshes == 1 && board.sleeps == 1 && !board.sound);
    CHECK(board.used == 28800);
    for (size_t i = 0; i < board.used; ++i) CHECK(board.pixels[i] == 0x11);
}

static void test_finding(void)
{
    CHECK(event(OST_EV_LOST, 1) == 0 && ost_app_state() == OST_APP_FINDING);
    CHECK(board.last.interval_ms == 250 && board.last.data[22] == 1);
    const uint8_t first = board.last.data[23];
    board.now += 2 * FINDER_ROTATION_MS;
    CHECK(event(OST_EV_TICK, 0) == 0 && board.id == first);
    CHECK(event(OST_EV_RING, 2) == 0 && board.sound);
    CHECK(FEED(white_prepare) == -EBUSY);
    CHECK(event(OST_EV_NEXT, 0) == -EBUSY);
    CHECK(event(OST_EV_OWNER, 0) == 0 && !board.sound);
    CHECK(ost_app_state() == OST_APP_FINDING && event(OST_EV_RING, 1) == -EACCES);
    board.now += FINDER_ROTATION_MS;
    CHECK(event(OST_EV_TICK, 0) == 0 && board.last.data[23] != first);
    CHECK(event(OST_EV_LOST, 0) == 0 && ost_app_state() == OST_APP_IDLE);
    CHECK(board.last.interval_ms == 1000 && board.last.data[22] == 0);
    CHECK(event(OST_EV_OWNER, 1) == 0);
    CHECK(FEED(ring_request) == 0 && ost_app_state() == OST_APP_FINDING);
    board.now += 2999;
    CHECK(event(OST_EV_TICK, 0) == 0 && board.sound);
    ++board.now;
    CHECK(event(OST_EV_TICK, 0) == 0 && !board.sound && ost_app_state() == OST_APP_IDLE);
    CHECK(event(OST_EV_MUTE, 1) == 0 && FEED(ring_request) == -EACCES);
    CHECK(event(OST_EV_MUTE, 0) == 0 && event(OST_EV_RING, 5) == 0);
    CHECK(event(OST_EV_STOP_RING, 0) == 0 && ost_app_state() == OST_APP_IDLE);
}

static void test_saved_images(void)
{
    unsigned previous = board.refreshes;
    CHECK(FEED(short_prepare) == 0 && FEED(white_page) == 0 && FEED(save11) == 0);
    CHECK(ost_app_state() == OST_APP_IDLE && gallery_current() == 4 && gallery_count() == 2);
    CHECK(event(OST_EV_TICK, 0) == 0 && board.refreshes == previous);
    CHECK(event(OST_EV_NEXT, 0) == 0 && gallery_current() == 11);
    CHECK(ost_app_state() == OST_APP_REFRESHING && event(OST_EV_TICK, 0) == 0);

    CHECK(event(OST_EV_LOST, 1) == 0);
    CHECK(FEED(colors_prepare) == 0);
    for (size_t i = 0; i < sizeof colors_pages; ++i)
        CHECK(feed(colors_pages + i, 1) == 0);
    CHECK(ost_app_state() == OST_APP_RECEIVING && FEED(confirm4) == 0);
    CHECK(event(OST_EV_OWNER, 0) == 0 && ost_app_state() == OST_APP_REFRESHING);
    CHECK(event(OST_EV_TICK, 0) == 0 && ost_app_state() == OST_APP_FINDING);
    CHECK(board.refreshes == previous + 2 && gallery_current() == 4);
    CHECK(board.used == sizeof colors_frame && !memcmp(board.pixels, colors_frame, board.used));
    CHECK(event(OST_EV_LOST, 0) == 0 && event(OST_EV_OWNER, 1) == 0);
}

static void test_abort(void)
{
    unsigned previous = board.refreshes;
    CHECK(FEED(white_prepare) == 0 && FEED(bad_xtek_page) == -EBADMSG);
    CHECK(ost_app_state() == OST_APP_IDLE);
    CHECK(FEED(white_prepare) == 0 && feed(white_page, 123) == 0);
    CHECK(event(OST_EV_OWNER, 0) == -ENODATA && ost_app_state() == OST_APP_IDLE);
    CHECK(FEED(confirm4) == -EACCES && event(OST_EV_OWNER, 1) == 0);
    CHECK(FEED(confirm4) == -EPROTO);
    board.now = UINT32_MAX - 100;
    CHECK(FEED(white_prepare) == 0 && FEED(white_page) == 0);
    board.now += OST_APP_RX_TIMEOUT_MS - 1;
    CHECK(event(OST_EV_TICK, 0) == 0 && ost_app_state() == OST_APP_RECEIVING);
    ++board.now;
    CHECK(event(OST_EV_TICK, 0) == -ETIMEDOUT && ost_app_state() == OST_APP_IDLE);
    CHECK(FEED(confirm4) == -EPROTO && board.refreshes == previous);
    CHECK(gallery_load(4, board.pixels) == 0);
    CHECK(!memcmp(board.pixels, colors_frame, sizeof colors_frame));
}

static void test_panel_failure(void)
{
    unsigned sleeps = board.sleeps;
    CHECK(FEED(one_write) == 0 && ost_app_state() == OST_APP_REFRESHING);
    board.stuck = true;
    CHECK(event(OST_EV_TICK, 0) == -ETIMEDOUT);
    CHECK(board.sleeps == sleeps && gallery_current() == 0);
    CHECK(ost_app_state() == OST_APP_IDLE);
    board.stuck = false;
    CHECK(FEED(refresh) == 0 && event(OST_EV_TICK, 0) == 0);
    CHECK(board.sleeps == sleeps + 1 && !board.sound);
}

static void test_coalesced_commands(void)
{
    unsigned before = board.refreshes;
    CHECK(FEED(show_then_replace) == 0 && ost_app_state() == OST_APP_REFRESHING);
    CHECK(event(OST_EV_TICK, 0) == 0 && board.refreshes == before + 1);
    CHECK(board.used == OST_FRAME_BYTES);
    for (size_t i = 0; i < board.used; ++i)
        CHECK(board.pixels[i] == stripe_pattern[i % sizeof stripe_pattern]);
    CHECK(gallery_load(4, board.pixels) == 0);
    for (size_t i = 0; i < board.used; ++i) CHECK(board.pixels[i] == 0x11);

    board.reset_error = -EIO;
    CHECK(event(OST_EV_REFRESH, 0) == 0 && event(OST_EV_TICK, 0) == -EIO);
    CHECK(ost_app_state() == OST_APP_IDLE && board.refreshes == before + 1);
    board.reset_error = 0;
}

static void test_radio_outage(void)
{
    unsigned before = board.refreshes;
    CHECK(event(OST_EV_OWNER, 0) == 0);
    CHECK(event(OST_EV_REFRESH, 0) == 0);
    board.id_error = -EAGAIN;
    board.now += FINDER_ROTATION_MS;
    CHECK(event(OST_EV_TICK, 0) == -EAGAIN && !board.advertising);
    CHECK(board.refreshes == before + 1 && ost_app_state() == OST_APP_IDLE);
    board.id_error = 0;
    CHECK(event(OST_EV_TICK, 0) == 0 && board.advertising);
    CHECK(board.refreshes == before + 1);
}

static void test_shutdown(void)
{
    CHECK(event(OST_EV_OWNER, 1) == 0 && event(OST_EV_RING, 5) == 0);
    board.sound_error = -EIO;
    CHECK(event(OST_EV_OWNER, 0) == -EIO && board.sound);
    CHECK(ost_app_shutdown() == -EIO && !board.advertising);
    board.sound_error = 0;
    CHECK(ost_app_shutdown() == 0 && !board.sound);
    CHECK(ost_app_init(path, &panel, &port) == 0 && gallery_count() == 3);
    CHECK(event(OST_EV_REFRESH, 0) == 0 && event(OST_EV_TICK, 0) == 0);
    board.stop_error = -EIO;
    CHECK(ost_app_shutdown() == -EIO && board.advertising);
    board.stop_error = 0;
    CHECK(ost_app_shutdown() == 0 && !board.advertising);
}

int main(void)
{
    int fd = mkstemp(path);
    CHECK(fd >= 0 && close(fd) == 0);
    CHECK(atexit(cleanup) == 0);
    test_startup();
    test_upload();
    test_finding();
    test_saved_images();
    test_abort();
    test_panel_failure();
    test_coalesced_commands();
    test_radio_outage();
    test_shutdown();
    puts("App: four states, owner events, BLE -> gallery -> EPD, abort and recovery OK");
    return 0;
}
