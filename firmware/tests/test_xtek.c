#include "ble_proto.h"
#include "xtek.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do {                                                    \
    if (!(expr)) {                                                         \
        fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #expr);  \
        exit(EXIT_FAILURE);                                                \
    }                                                                      \
} while (0)

/* Reference bytes from tools/xte_protocol.py, pack_six_color(..., 5, 2). */
static const uint8_t pixels[] = {0xf0, 1, 2, 3, 5, 6, 0, 1, 2, 3};
static const uint8_t packed[] = {0x01, 0x23, 0x50, 0x00, 0x60, 0x12, 0x30, 0x00};

/* build_xtek_image(packed, 5, 2): RLE expands this input, so use raw bytes. */
static const uint8_t raw_file[] = {
    'X', 'T', 'E', 'K', 0, 0, 1, 0x37, 0, 0, 0, 46, 1, 0, 0, 0, 17,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 2, 0, 0, 0, 0, 8,
    0x01, 0x23, 0x50, 0x00, 0x60, 0x12, 0x30, 0x00
};

static uint32_t byte_sum(const uint8_t *data, size_t len)
{
    uint32_t sum = 0;
    for (size_t i = 0; i < len; ++i)
        sum += data[i];
    return sum;
}

static void test_row_padding(void)
{
    uint8_t out[sizeof packed + 1];
    memset(out, 0xaa, sizeof out);
    CHECK(ost_pack_six_color(pixels, sizeof pixels, 5, 2, out, sizeof out) == sizeof packed);
    CHECK(memcmp(out, packed, sizeof packed) == 0);
    CHECK(out[sizeof packed] == 0xaa);
}

static void test_raw_image(void)
{
    struct ost_xtek_header h;
    uint8_t frame[sizeof packed];
    uint8_t encoded[sizeof raw_file];
    CHECK(ost_xtek_parse_image(raw_file, sizeof raw_file, &h, frame, sizeof frame) == sizeof packed);
    CHECK(h.checksum == 0x137 && h.total_len == sizeof raw_file);
    CHECK(h.file_type == 1 && h.header_offset == 17);
    CHECK(h.width == 5 && h.height == 2);
    CHECK(!ost_xtek_is_panel_image(&h));
    CHECK(h.compressed == 0 && h.body_len == sizeof packed);
    CHECK(memcmp(frame, packed, sizeof packed) == 0);
    CHECK(ost_xtek_build_image(frame, sizeof frame, 5, 2, true,
                               encoded, sizeof encoded) == sizeof raw_file);
    CHECK(memcmp(encoded, raw_file, sizeof raw_file) == 0);
}

static void test_equal_size_rle(void)
{
    /* The Python builder selects RLE even when the two lengths are equal. */
    const uint8_t runs[] = {0, 0, 0x11, 0x11, 0x22, 0x22, 0x33, 0x33};
    const uint8_t payload[] = {2, 0, 2, 0x11, 2, 0x22, 2, 0x33};
    uint8_t file[OST_XTEK_HEADER_BYTES + sizeof runs];
    CHECK(ost_xtek_build_image(runs, sizeof runs, 8, 2, true, file, sizeof file) == sizeof file);
    CHECK(file[7] == 0x93 && file[33] == 1);
    CHECK(memcmp(file + OST_XTEK_HEADER_BYTES, payload, sizeof payload) == 0);
    CHECK(ost_xtek_build_image(runs, sizeof runs, 8, 2, false, file, sizeof file) == sizeof file);
    CHECK(file[7] == 0xf0 && file[33] == 0);
    CHECK(memcmp(file + OST_XTEK_HEADER_BYTES, runs, sizeof runs) == 0);
}

static void test_full_panel(void)
{
    /* Python reference: 14,400 bytes per half, 56 full runs + 120 bytes. */
    uint8_t file[266] = {
        'X', 'T', 'E', 'K', 0, 0, 0x7a, 0xe9, 0, 0, 1, 10, 1, 0, 0, 0, 17,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 240, 0, 0, 0, 240, 1, 0, 0, 0, 228
    };
    for (size_t i = 0; i < 114; ++i) {
        file[38 + 2 * i] = (i == 56 || i == 113) ? 120 : 255;
        file[39 + 2 * i] = 0x11;
    }
    static uint8_t indices[OST_IMG_W * OST_IMG_H];
    static uint8_t expected[OST_FRAME_BYTES];
    static uint8_t decoded[OST_FRAME_BYTES];
    uint8_t encoded[sizeof file];
    struct ost_xtek_header h;
    memset(indices, 1, sizeof indices);
    CHECK(ost_pack_six_color(indices, sizeof indices, OST_IMG_W, OST_IMG_H,
                             expected, sizeof expected) == 28800);
    CHECK(byte_sum(expected, sizeof expected) == 489600);
    CHECK(ost_xtek_parse_image(file, sizeof file, &h, NULL, 0) == 28800);
    CHECK(h.width == OST_IMG_W && h.height == OST_IMG_H);
    CHECK(ost_xtek_is_panel_image(&h));
    CHECK(h.checksum == 0x7ae9 && h.total_len == 266);
    CHECK(h.compressed == 1 && h.body_len == 228);
    CHECK(ost_xtek_parse_image(file, sizeof file, &h, decoded, sizeof decoded) == 28800);
    CHECK(memcmp(decoded, expected, sizeof expected) == 0);
    CHECK(ost_xtek_build_image(expected, sizeof expected, OST_IMG_W, OST_IMG_H,
                               true, encoded, sizeof encoded) == sizeof file);
    CHECK(memcmp(encoded, file, sizeof file) == 0);

    const uint8_t palette[] = {0, 1, 2, 3, 5, 6};
    for (size_t i = 0; i < sizeof indices; ++i)
        indices[i] = palette[i % sizeof palette];
    CHECK(ost_pack_six_color(indices, sizeof indices, OST_IMG_W, OST_IMG_H,
                             expected, sizeof expected) == 28800);
    CHECK(byte_sum(expected, sizeof expected) == 0x11df00);

    /* 239 pixels still occupy 120 bytes per row. Check dimensions, not just length. */
    memset(expected, 0, sizeof expected);
    CHECK(ost_xtek_build_image(expected, sizeof expected, 239, 240,
                               true, encoded, sizeof encoded) == sizeof encoded);
    CHECK(ost_xtek_parse_image(encoded, sizeof encoded, &h, NULL, 0) == OST_FRAME_BYTES);
    CHECK(!ost_xtek_is_panel_image(&h));
}

static void test_buffer_limits(void)
{
    uint8_t out[sizeof raw_file];
    memset(out, 0xa5, sizeof out);
    CHECK(!ost_pack_six_color(pixels, sizeof pixels - 1, 5, 2, out, sizeof out));
    CHECK(!ost_pack_six_color(pixels, sizeof pixels, 5, 2, out, sizeof packed - 1));
    CHECK(!ost_pack_six_color(pixels, sizeof pixels, 0, 2, out, sizeof out));
    CHECK(!ost_pack_six_color(pixels, sizeof pixels, UINT32_MAX, 2, out, sizeof out));
    CHECK(!ost_pack_six_color(NULL, sizeof pixels, 5, 2, out, sizeof out));
    CHECK(!ost_pack_six_color(pixels, sizeof pixels, 5, 2, NULL, sizeof out));
    CHECK(!ost_xtek_build_image(packed, sizeof packed - 1, 5, 2, false, out, sizeof out));
    CHECK(!ost_xtek_build_image(packed, sizeof packed, 5, 2, true, out, sizeof out - 1));
    CHECK(!ost_xtek_build_image(NULL, sizeof packed, 5, 2, true, out, sizeof out));
    CHECK(!ost_xtek_build_image(packed, sizeof packed, 5, 2, true, NULL, sizeof out));
    for (size_t i = 0; i < sizeof out; ++i)
        CHECK(out[i] == 0xa5);
}

static void expect_rejection(const uint8_t *file, size_t len, size_t capacity)
{
    struct ost_xtek_header header = {.checksum = UINT32_MAX};
    uint8_t frame[sizeof packed];
    memset(frame, 0xa5, sizeof frame);
    CHECK(!ost_xtek_parse_image(file, len, &header, frame, capacity));
    CHECK(header.checksum == UINT32_MAX);
    for (size_t i = 0; i < sizeof frame; ++i)
        CHECK(frame[i] == 0xa5);
}

/* Recompute the checksum so malformed fields exercise the structural checks. */
static void update_checksum(uint8_t *file, size_t len)
{
    uint32_t sum = byte_sum(file + 12, len - 12);
    for (size_t i = 0; i < 4; ++i) {
        file[7 - i] = (uint8_t)sum;
        sum >>= 8;
    }
}

static void test_invalid_files(void)
{
    uint8_t buf[sizeof raw_file];
    const uint8_t changes[][2] = {
        {0, 'X' + 1}, {7, 0}, {11, 45}, {12, 2}, {16, 18}, {17, 1},
        {25, 0xff}, {28, 0}, {32, 0}, {32, 241}, {33, 2}, {37, 7},
    };
    for (size_t i = 0; i < sizeof changes / sizeof changes[0]; ++i) {
        memcpy(buf, raw_file, sizeof buf);
        buf[changes[i][0]] = changes[i][1];
        if (changes[i][0] >= 12)
            update_checksum(buf, sizeof buf);
        expect_rejection(buf, sizeof buf, sizeof packed);
    }
    for (size_t len = 0; len < sizeof raw_file; ++len)
        expect_rejection(raw_file, len, sizeof packed);
    expect_rejection(raw_file, sizeof raw_file, sizeof packed - 1);
    expect_rejection(NULL, sizeof raw_file, sizeof packed);
    CHECK(!ost_xtek_parse_image(raw_file, sizeof raw_file, NULL, NULL, 0));
}

static void test_invalid_rle(void)
{
    uint8_t file[42] = {
        'X', 'T', 'E', 'K', 0, 0, 0, 0x6d, 0, 0, 0, 42, 1, 0, 0, 0, 17,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 2, 1, 0, 0, 0, 4,
        4, 0x11, 4, 0x33
    };
    struct ost_xtek_header h;
    CHECK(ost_xtek_parse_image(file, sizeof file, &h, NULL, 0) == 8);
    /* Zero run, short/long output, and an otherwise exact run crossing halfway. */
    const uint8_t counts[][2] = {{0, 8}, {4, 3}, {4, 5}, {5, 3}};
    for (size_t i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
        file[38] = counts[i][0];
        file[40] = counts[i][1];
        update_checksum(file, sizeof file);
        expect_rejection(file, sizeof file, 8);
        CHECK(!ost_xtek_parse_image(file, sizeof file, &h, NULL, 0));
    }
    file[38] = 4;
    file[11] = 41;
    file[37] = 3; /* trailing count without a value */
    update_checksum(file, 41);
    expect_rejection(file, 41, 8);
}

int main(void)
{
    test_row_padding();
    test_raw_image();
    test_equal_size_rle();
    test_full_panel();
    test_buffer_limits();
    test_invalid_files();
    test_invalid_rle();
    puts("XTEK host tests passed");
    return EXIT_SUCCESS;
}
