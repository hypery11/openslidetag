#pragma once

#include "ble_proto.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Host-order fields for single-image XTEK files. Never cast wire bytes to
 * this struct. The additive checksum covers file[12:] and is not a CRC32. */
struct ost_xtek_header {
    uint32_t checksum;
    uint32_t total_len;
    uint32_t header_offset;
    uint32_t width;
    uint32_t height;
    uint32_t body_len;
    uint8_t file_type;
    uint8_t compressed;
};

/* Like tools/xte_protocol.py, take the low nibble of each XT palette index
 * (0 black, 1 white, 2 yellow, 3 red, 5 blue, 6 green). Pack left pixel
 * first in the high nibble, padding each row to a multiple of four pixels.
 * Dimensions must be positive and fit the OST panel. Buffers must not overlap.
 * Return bytes written, or zero on invalid input or insufficient space. */
size_t ost_pack_six_color(const uint8_t *indices, size_t count,
                          uint32_t width, uint32_t height,
                          uint8_t *out, size_t capacity);

/* Validate a complete single-image file and optionally unpack it into frame.
 * Pass NULL for frame to inspect just the header and validate the body.
 * Return the uncompressed byte count, or zero without changing the outputs.
 * The file, header and frame must not overlap. Only full-panel images may
 * be passed on to gallery_save() or epd_display_frame(). */
size_t ost_xtek_parse_image(const uint8_t *file, size_t len,
                            struct ost_xtek_header *header,
                            uint8_t *frame, size_t capacity);

/* After a successful parse, check both dimensions before using the gallery.
 * A narrower image with row padding can also occupy OST_FRAME_BYTES. */
static inline bool ost_xtek_is_panel_image(const struct ost_xtek_header *header)
{
    return header && header->width == OST_IMG_W && header->height == OST_IMG_H;
}

/* Encode an already packed frame. With compress=true, use RLE-half only
 * when it fits in the raw size. Output and frame must not overlap.
 * Return the file length, or zero without writing on error. */
size_t ost_xtek_build_image(const uint8_t *frame, size_t frame_len,
                            uint32_t width, uint32_t height, bool compress,
                            uint8_t *file, size_t capacity);
