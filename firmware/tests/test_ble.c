#define _POSIX_C_SOURCE 200809L
#include "ble_proto.h"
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

#define FEED(vector) ost_xte_rx_feed(&rx, (vector), sizeof (vector))

static struct ost_xte_rx rx;
static unsigned commands;
static char path[] = "ble-test-XXXXXX";
static uint8_t output[OST_FRAME_BYTES];

static void cleanup(void)
{
    gallery_close();
    remove(path);
}

static int on_command(void *user, uint8_t opcode, const uint8_t *params, size_t len)
{
    CHECK(user == &commands);
    if (opcode == 0x04) {
        /* This XTE opcode is not OST_OP_DELETE_INDEX. */
        CHECK(len == 2 && params[0] == 3 && params[1] == 4);
    } else if (opcode == 0x18) {
        CHECK(len == 248);
        for (size_t i = 0; i < len; ++i) CHECK(params[i] == i);
    } else if (opcode == 0x07) {
        CHECK(len == 4 && memcmp(params, "XTE\x01", len) == 0);
    } else {
        CHECK(opcode == 0x13 && len == 0);
    }
    ++commands;
    return 0;
}

static int feed_bytes(const uint8_t *data, size_t len)
{
    for (size_t i = 0; i < len; ++i) {
        int rc = ost_xte_rx_feed(&rx, data + i, 1);
        if (rc) return rc;
    }
    return 0;
}

static void test_commands(void)
{
    uint8_t pair[sizeof time_sync + sizeof refresh];
    memcpy(pair, time_sync, sizeof time_sync);
    memcpy(pair + sizeof time_sync, refresh, sizeof refresh);
    ost_xte_rx_init(&rx, NULL, NULL);
    CHECK(FEED(refresh) == -ENOTSUP);
    ost_xte_rx_init(&rx, on_command, &commands);
    CHECK(feed_bytes(time_sync, sizeof time_sync) == 0);
    CHECK(commands == 1);
    CHECK(ost_xte_rx_feed(&rx, pair, sizeof pair) == 0);
    CHECK(commands == 3);
    pair[5] ^= 1;
    CHECK(feed_bytes(pair, sizeof time_sync) == -EBADMSG);
    CHECK(FEED(pair) == -EBADMSG); /* discard the tail after a bad frame */
    CHECK(commands == 3);
    CHECK(ost_xte_rx_feed(&rx, refresh, sizeof refresh) == 0);
    CHECK(commands == 4);
    CHECK(feed_bytes(long_command, sizeof long_command) == 0);
    CHECK(commands == 5);
    CHECK(ost_xte_rx_feed(&rx, NULL, 0) == 0);
    CHECK(ost_xte_rx_feed(&rx, NULL, 1) == -EINVAL);
    CHECK(ost_xte_rx_finish(&rx) == 0);
}

static void check_white(uint8_t slot)
{
    CHECK(gallery_load(slot, output) == 0);
    for (size_t i = 0; i < sizeof output; ++i)
        CHECK(output[i] == 0x11);
}

static void check_colors(void)
{
    CHECK(gallery_load(4, output) == 0);
    CHECK(sizeof colors_frame == sizeof output);
    CHECK(memcmp(output, colors_frame, sizeof output) == 0);
}

static void test_upload(void)
{
    CHECK(feed_bytes(white_prepare, sizeof white_prepare) == 0);
    CHECK(feed_bytes(white_page, sizeof white_page) == 0);
    CHECK(gallery_count() == 0);
    CHECK(feed_bytes(confirm4, sizeof confirm4) == 0);
    CHECK(gallery_count() == 1 && gallery_current() == 4);
    check_white(4);

    CHECK(colors_pages[7] == 24);
    CHECK(feed_bytes(colors_prepare, sizeof colors_prepare) == 0);
    CHECK(feed_bytes(colors_pages, sizeof colors_pages) == 0);
    check_white(4); /* A verified last page alone cannot replace the slot. */
    CHECK(feed_bytes(confirm4, sizeof confirm4) == 0);
    CHECK(ost_xte_rx_finish(&rx) == 0);
    gallery_close();
    CHECK(gallery_open(path) == 0);
    CHECK(gallery_count() == 1 && gallery_current() == 4);
    check_colors();
}

static void test_rejected_images(void)
{
    uint8_t page[sizeof white_page], confirm[sizeof confirm4];
    memcpy(page, white_page, sizeof page);
    memcpy(confirm, confirm4, sizeof confirm);
    page[6] ^= 1;
    confirm[5] ^= 1;

    CHECK(FEED(white_prepare) == 0);
    CHECK(feed_bytes(page, sizeof page) == -EBADMSG);
    CHECK(FEED(confirm4) == -EPROTO);
    CHECK(FEED(white_prepare) == 0);
    CHECK(FEED(bad_xtek_page) == -EBADMSG); /* valid page, invalid file checksum */
    CHECK(FEED(confirm4) == -EPROTO);
    CHECK(FEED(white_prepare) == 0);
    CHECK(FEED(narrow_page) == -EBADMSG);
    CHECK(FEED(white_prepare) == 0 && FEED(white_page) == 0);
    CHECK(feed_bytes(confirm, sizeof confirm) == -EBADMSG);
    CHECK(FEED(confirm4) == -EPROTO); /* no stale image to promote */
    CHECK(FEED(white_prepare) == 0 && FEED(white_page) == 0);
    CHECK(FEED(confirm11) == -EPROTO); /* slot mismatch */
    CHECK(FEED(white_prepare) == 0 && FEED(white_page) == 0);
    CHECK(FEED(unsupported_action) == -ENOTSUP);
    CHECK(FEED(brush) == 0);
    CHECK(gallery_count() == 1 && gallery_current() == 4);
    check_colors();
}

static void test_malformed_frames(void)
{
    const uint8_t bad_magic[] = {'X', 'T', 'K'};
    const uint8_t bad_type[] = {'X', 'T', 'E', 4};
    const uint8_t short_cmd[] = {'X', 'T', 'E', 1, 6};
    const uint8_t empty_page[] = {'X', 'T', 'E', 2, 0, 9};
    const uint8_t large_page[] = {'X', 'T', 'E', 2, 4, 197}; /* 1221 */
    CHECK(FEED(bad_magic) == -EBADMSG);
    CHECK(FEED(bad_type) == -EPROTO);
    CHECK(FEED(short_cmd) == -EMSGSIZE);
    CHECK(FEED(empty_page) == -EMSGSIZE);
    CHECK(FEED(large_page) == -EMSGSIZE);
    CHECK(FEED(too_large) == -EMSGSIZE);
    CHECK(FEED(bad_slot) == -EINVAL);
    CHECK(FEED(bad_confirm) == -EMSGSIZE);
    CHECK(FEED(wrong_length) == 0 && FEED(white_page) == -EMSGSIZE);
    CHECK(FEED(white_page) == -EPROTO);
    CHECK(FEED(confirm4) == -EPROTO);
    CHECK(ost_xte_rx_finish(&rx) == 0);
    check_colors();
}

static void test_page_sequence(void)
{
    enum { FULL = OST_XTE_PAGE_HEADER + OST_XTE_PAGE_PAYLOAD };
    uint8_t second[FULL];
    memcpy(second, colors_pages + FULL, FULL);
    CHECK(FEED(colors_prepare) == 0 && FEED(second) == -EPROTO); /* skipped first */
    CHECK(FEED(colors_prepare) == 0);
    CHECK(ost_xte_rx_feed(&rx, colors_pages, FULL) == 0);
    CHECK(ost_xte_rx_feed(&rx, colors_pages, FULL) == -EPROTO); /* repeated first */
    ++second[7];
    ++second[6]; /* preserve the checksum but change the advertised page count */
    CHECK(FEED(colors_prepare) == 0);
    CHECK(ost_xte_rx_feed(&rx, colors_pages, FULL) == 0);
    CHECK(FEED(second) == -EPROTO);
    CHECK(FEED(colors_prepare) == 0);
    CHECK(ost_xte_rx_feed(&rx, colors_pages, FULL) == 0);
    CHECK(FEED(confirm4) == -EPROTO); /* premature commit */
    CHECK(FEED(white_prepare) == 0);
    CHECK(ost_xte_rx_feed(&rx, colors_pages, FULL) == -EMSGSIZE);
    check_colors();
}

static void test_interruption(void)
{
    /* Every possible truncation, including a complete image missing its
     * final confirmation byte, must leave the target slot empty. */
    for (size_t cut = 1; cut < sizeof one_write; ++cut) {
        CHECK(ost_xte_rx_feed(&rx, one_write, cut) == 0);
        CHECK(ost_xte_rx_finish(&rx) == -ENODATA);
        CHECK(gallery_load(0, output) == -ENOENT);
    }
    CHECK(FEED(white_prepare) == 0 && FEED(white_page) == 0);
    CHECK(ost_xte_rx_finish(&rx) == -ENODATA);
    CHECK(FEED(confirm4) == -EPROTO);
    CHECK(FEED(white_prepare) == 0 && FEED(white_page) == 0);
    CHECK(FEED(colors_prepare) == 0 && FEED(confirm4) == -EPROTO);
    check_colors();

    /* A failed gallery commit must not cancel another writer's staging. */
    CHECK(gallery_stage_begin(8, 0) == 0);
    CHECK(FEED(white_prepare) == 0 && FEED(white_page) == 0);
    CHECK(FEED(confirm4) == -EBUSY);
    CHECK(gallery_stage_write(colors_frame, 1) == 0);
    gallery_abort();
    CHECK(FEED(confirm4) == -EPROTO);
    check_colors();
}

static void test_multipage_rle(void)
{
    /* A bad second page must invalidate the whole upload, including page 0. */
    const size_t full = OST_XTE_PAGE_HEADER + OST_XTE_PAGE_PAYLOAD;
    uint8_t damaged[sizeof striped_pages];
    memcpy(damaged, striped_pages, sizeof damaged);
    damaged[full + OST_XTE_PAGE_HEADER] ^= 1;
    CHECK(FEED(striped_prepare) == 0);
    CHECK(feed_bytes(damaged, sizeof damaged) == -EBADMSG);
    CHECK(ost_xte_rx_feed(&rx, striped_pages + full, sizeof striped_pages - full) == -EPROTO);
    CHECK(FEED(confirm4) == -EPROTO);
    check_colors();

    CHECK(FEED(striped_prepare) == 0);
    CHECK(feed_bytes(striped_pages, sizeof striped_pages) == 0);
    CHECK(FEED(confirm4) == 0);
    CHECK(gallery_load(4, output) == 0);
    for (size_t i = 0; i < sizeof output; ++i)
        CHECK(output[i] == stripe_pattern[i % sizeof stripe_pattern]);
}

static void test_fragmentation(void)
{
    /* The next call can cross an entire page boundary. Interleave a
     * command, as a keep-alive can arrive while pages are being sent. */
    const size_t full = OST_XTE_PAGE_HEADER + OST_XTE_PAGE_PAYLOAD;
    const size_t chunks[] = {244, 1, 20, 1231, 17, 180, 100};
    CHECK(FEED(colors_prepare) == 0);
    CHECK(ost_xte_rx_feed(&rx, colors_pages, full) == 0);
    unsigned before = commands;
    CHECK(FEED(time_sync) == 0 && commands == before + 1);
    size_t off = full;
    for (size_t i = 0; off < sizeof colors_pages; ++i) {
        size_t len = chunks[i % (sizeof chunks / sizeof chunks[0])];
        if (len > sizeof colors_pages - off) len = sizeof colors_pages - off;
        CHECK(ost_xte_rx_feed(&rx, colors_pages + off, len) == 0);
        off += len;
    }
    CHECK(FEED(confirm4) == 0);
    check_colors();

    CHECK(FEED(short_prepare) == 0 && FEED(white_page) == 0);
    CHECK(FEED(save11) == 0 && gallery_current() == 4);
    check_white(11);
    CHECK(FEED(no_slot_prepare) == 0 && FEED(white_page) == 0);
    CHECK(FEED(confirm11) == 0 && gallery_current() == 11);
    CHECK(FEED(one_write) == 0 && gallery_current() == 0);
    CHECK(gallery_count() == 3);
    check_white(0);
    CHECK(ost_xte_rx_finish(&rx) == 0);
}

int main(void)
{
    test_commands();
    int fd = mkstemp(path);
    CHECK(fd >= 0);
    CHECK(atexit(cleanup) == 0);
    CHECK(close(fd) == 0);
    CHECK(gallery_open(path) == 0);
    test_upload();
    test_rejected_images();
    test_malformed_frames();
    test_page_sequence();
    test_interruption();
    test_multipage_rle();
    test_fragmentation();
    puts("BLE XTE: Python frames (1, 4, 24 pages), fragmentation, checksums, recovery and gallery OK");
    return 0;
}
