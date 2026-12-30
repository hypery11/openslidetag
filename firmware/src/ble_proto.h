#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* OpenSlideTag public GATT (clean-room, not RETO proprietary).
 * Service  0xOST0: use 128-bit base below for production firmware.
 * Image service UUID:  8f9a0001-4b2e-4c1a-9d3f-6f2a1b0c0001 (example base)
 * Ctrl  char: write start/end/index/crc, notify on complete
 * Data  char: write-without-response chunks (offset in ctrl header)
 * Status char: notify battery/gallery/mute state
 */
#define OST_IMG_W 240
#define OST_IMG_H 240
#define OST_FRAME_BYTES 28800u /* 240*240*4bpp/8 */
#define OST_MAX_IMAGES 12u

enum ost_opcode {
    OST_OP_START_UPLOAD = 0x01, /* followed by index + crc32 (LE) */
    OST_OP_END_UPLOAD = 0x02,
    OST_OP_SHOW_INDEX = 0x03,
    OST_OP_DELETE_INDEX = 0x04,
    OST_OP_SET_MUTE = 0x05,     /* 1 byte: 0=beep allowed, 1=muted (default muted for upload) */
    OST_OP_RING = 0x06,         /* finder ring, seconds byte */
    OST_OP_SET_ROTATE_HOUR = 0x07,
};

struct ost_status {
    uint8_t battery_pct;
    uint8_t image_count;
    uint8_t current_index;
    uint8_t muted;
    uint16_t fw_version; /* e.g. 0x0100 = 1.0 */
};

/* Optional FFE0 UART transparent service (HM-10 de-facto standard layout).
 * Service FFE0, FFE1 = read/notify (device -> phone), FFE2 = write (phone -> device).
 * Use as an open debug/factory console so generic BLE serial apps work without
 * our app. Text commands, one per line, e.g.: PING / BATT / NAME / IMG 3 / MUTE 1
 * Security: enable only in dev/factory builds, or require bonded+encrypted link
 * plus the same auth as the XT channel in release builds. Never expose raw
 * factory/DFU commands on this service without auth.
 */
#define OST_FFE_SERVICE 0xFFE0
#define OST_FFE_TX_CHAR 0xFFE1 /* notify to phone */
#define OST_FFE_RX_CHAR 0xFFE2 /* write from phone */

/* XTE transport (docs/04). The opcodes below belong to a different wire
 * protocol from enum ost_opcode, even where their numeric values match. */
#define OST_XTE_PAGE_HEADER 9u
#define OST_XTE_PAGE_PAYLOAD 1211u
#define OST_XTEK_HEADER_BYTES 38u

enum ost_xte_opcode {
    OST_XTE_PREPARE = 0x01,
    OST_XTE_IMAGE_CONFIRM = 0x1b,
};

enum ost_xte_state {
    OST_XTE_IDLE,
    OST_XTE_RECEIVING,
    OST_XTE_READY, /* complete, validated image awaiting 0x1b */
};

/* Opcodes other than 0x01 and 0x1b. The callback owns parameter validation, must
 * return 0 or -errno, and must not retain params or re-enter the receiver. */
typedef int (*ost_xte_command_fn)(void *user, uint8_t opcode,
                                  const uint8_t *params, size_t len);
typedef int (*ost_xte_display_fn)(void *user, uint8_t slot);

/* One caller-owned receiver per stream. Use static storage on small stacks.
 * Fields are private to the parser. No allocation depends on wire lengths. */
struct ost_xte_rx {
    ost_xte_command_fn on_command;
    ost_xte_display_fn on_display;
    void *user;
    size_t wire_used, wire_needed;
    uint8_t wire[OST_XTE_PAGE_HEADER + OST_XTE_PAGE_PAYLOAD];
    enum ost_xte_state state;
    uint8_t slot, total_pages, next_page;
    size_t file_used, file_needed;
    uint8_t file[OST_XTEK_HEADER_BYTES + OST_FRAME_BYTES];
    uint8_t frame[OST_FRAME_BYTES];
};

/* Pass a non-NULL receiver. Incoming images require an open gallery.
 * Without a callback, unrelated command opcodes return -ENOTSUP. */
void ost_xte_rx_init(struct ost_xte_rx *rx, ost_xte_command_fn on_command, void *user);
/* Optional post-commit notification, only for save-and-display (0x1b/1).
 * Uses the init callback context. A callback error cannot undo the save. */
void ost_xte_rx_set_display(struct ost_xte_rx *rx, ost_xte_display_fn on_display);
bool ost_xte_rx_pending(const struct ost_xte_rx *rx);
/* A fragment may contain part of a frame, several frames, or both.
 * Return 0 on success (including partial input). On -errno, drop the
 * unfinished transfer and the rest of this fragment. Restart at a frame
 * boundary. Already dispatched commands are not rolled back. */
int ost_xte_rx_feed(struct ost_xte_rx *rx, const uint8_t *data, size_t len);
/* Call on disconnect or timeout. Discard partial input, retaining the
 * callback. Return -ENODATA if a frame or upload was unfinished. */
int ost_xte_rx_finish(struct ost_xte_rx *rx);
