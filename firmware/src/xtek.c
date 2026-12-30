#include "xtek.h"

#include <string.h>

/* On-wire offsets, independent of host endianness and struct padding. */
enum {
    OFF_CHECKSUM = 4,
    OFF_TOTAL_LEN = 8,
    OFF_FILE_TYPE = 12,
    OFF_HEADER_OFFSET = 13,
    OFF_IMAGE_HEADER = 17,
    OFF_WIDTH = 25,
    OFF_HEIGHT = 29,
    OFF_COMPRESSED = 33,
    OFF_BODY_LEN = 34,
};
static const uint8_t reserved[OFF_WIDTH - OFF_IMAGE_HEADER] = {0};

_Static_assert(OFF_BODY_LEN + 4 == OST_XTEK_HEADER_BYTES, "wrong XTEK header size");
_Static_assert(((OST_IMG_W + 3u) / 4u) * 2u * OST_IMG_H == OST_FRAME_BYTES,
               "packed panel dimensions must match the gallery frame size");

static size_t frame_size(uint32_t width, uint32_t height)
{
    if (width == 0 || width > OST_IMG_W || height == 0 || height > OST_IMG_H)
        return 0;
    return ((width + 3u) / 4u) * 2u * height;
}

size_t ost_pack_six_color(const uint8_t *indices, size_t count,
                          uint32_t width, uint32_t height,
                          uint8_t *out, size_t capacity)
{
    const size_t size = frame_size(width, height);
    if (!indices || !out || !size || count < width * height || capacity < size)
        return 0;

    const size_t stride = size / height;
    for (size_t y = 0; y < height; ++y) {
        const uint8_t *row = indices + y * width;
        for (size_t i = 0; i < stride; ++i) {
            const size_t x = i * 2;
            const unsigned hi = x < width ? row[x] & 0x0fu : 0;
            const unsigned lo = x + 1 < width ? row[x + 1] & 0x0fu : 0;
            out[y * stride + i] = (uint8_t)((hi << 4) | lo);
        }
    }
    return size;
}

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static void write_be32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

static uint32_t file_checksum(const uint8_t *file, size_t len)
{
    uint32_t sum = 0;
    for (size_t i = OFF_FILE_TYPE; i < len; ++i)
        sum += file[i];
    return sum;
}

/* Each half is encoded independently. Validate both before touching frame. */
static bool valid_rle(const uint8_t *body, size_t len, size_t size)
{
    if (len % 2 || len > size)
        return false;

    size_t pos = 0;
    for (size_t i = 0; i < len; i += 2) {
        const size_t limit = pos < size / 2 ? size / 2 : size;
        if (!body[i] || body[i] > limit - pos)
            return false;
        pos += body[i];
    }
    return pos == size;
}

size_t ost_xtek_parse_image(const uint8_t *file, size_t len,
                            struct ost_xtek_header *header,
                            uint8_t *frame, size_t capacity)
{
    if (!file || !header || len < OST_XTEK_HEADER_BYTES ||
        len > OST_XTEK_HEADER_BYTES + OST_FRAME_BYTES || memcmp(file, "XTEK", 4))
        return 0;

    const struct ost_xtek_header h = {
        .checksum = read_be32(file + OFF_CHECKSUM),
        .total_len = read_be32(file + OFF_TOTAL_LEN),
        .file_type = file[OFF_FILE_TYPE],
        .header_offset = read_be32(file + OFF_HEADER_OFFSET),
        .width = read_be32(file + OFF_WIDTH),
        .height = read_be32(file + OFF_HEIGHT),
        .compressed = file[OFF_COMPRESSED],
        .body_len = read_be32(file + OFF_BODY_LEN),
    };
    const size_t size = frame_size(h.width, h.height);
    if (h.total_len != len || h.file_type != 1 || h.header_offset != OFF_IMAGE_HEADER ||
        memcmp(file + OFF_IMAGE_HEADER, reserved, sizeof reserved) || !size ||
        h.body_len != len - OST_XTEK_HEADER_BYTES || (frame && capacity < size) ||
        h.checksum != file_checksum(file, len))
        return 0;

    const uint8_t *body = file + OST_XTEK_HEADER_BYTES;
    if (h.compressed == 0) {
        if (h.body_len != size)
            return 0;
        if (frame)
            memcpy(frame, body, size);
    } else if (h.compressed == 1) {
        if (!valid_rle(body, h.body_len, size))
            return 0;
        if (frame) {
            for (size_t i = 0; i < h.body_len; i += 2) {
                memset(frame, body[i + 1], body[i]);
                frame += body[i];
            }
        }
    } else {
        return 0;
    }
    *header = h;
    return size;
}

/* A NULL destination sizes the payload without a second frame buffer. */
static size_t encode_rle(const uint8_t *frame, size_t size, uint8_t *out)
{
    size_t written = 0;
    for (size_t pos = 0; pos < size;) {
        const size_t limit = pos < size / 2 ? size / 2 : size;
        const uint8_t value = frame[pos++];
        uint8_t count = 1;
        while (pos < limit && count < UINT8_MAX && frame[pos] == value) {
            ++count;
            ++pos;
        }
        if (out) {
            out[written] = count;
            out[written + 1] = value;
        }
        written += 2;
    }
    return written;
}

size_t ost_xtek_build_image(const uint8_t *frame, size_t frame_len,
                            uint32_t width, uint32_t height, bool compress,
                            uint8_t *file, size_t capacity)
{
    const size_t size = frame_size(width, height);
    if (!frame || !file || !size || frame_len != size)
        return 0;

    const size_t encoded = compress ? encode_rle(frame, size, NULL) : 0;
    const bool use_rle = compress && encoded <= size;
    const size_t body_len = use_rle ? encoded : size;
    const size_t len = OST_XTEK_HEADER_BYTES + body_len;
    if (capacity < len)
        return 0;

    memcpy(file, "XTEK", 4);
    write_be32(file + OFF_TOTAL_LEN, (uint32_t)len);
    file[OFF_FILE_TYPE] = 1;
    write_be32(file + OFF_HEADER_OFFSET, OFF_IMAGE_HEADER);
    memcpy(file + OFF_IMAGE_HEADER, reserved, sizeof reserved);
    write_be32(file + OFF_WIDTH, width);
    write_be32(file + OFF_HEIGHT, height);
    file[OFF_COMPRESSED] = use_rle;
    write_be32(file + OFF_BODY_LEN, (uint32_t)body_len);

    uint8_t *body = file + OST_XTEK_HEADER_BYTES;
    if (use_rle)
        encode_rle(frame, size, body);
    else
        memcpy(body, frame, size);
    write_be32(file + OFF_CHECKSUM, file_checksum(file, len));
    return len;
}
