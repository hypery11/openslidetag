#include "ble_proto.h"
#include "gallery.h"
#include "xtek.h"

#include <errno.h>
#include <string.h>

enum { XTE_COMMAND = 1, XTE_PAGE = 2, COMMAND_HEADER = 7 };

static void reset(struct ost_xte_rx *rx)
{
    rx->wire_used = 0;
    rx->wire_needed = 0;
    rx->state = OST_XTE_IDLE;
}

void ost_xte_rx_init(struct ost_xte_rx *rx, ost_xte_command_fn on_command, void *user)
{
    rx->on_command = on_command;
    rx->on_display = NULL;
    rx->user = user;
    reset(rx);
}

void ost_xte_rx_set_display(struct ost_xte_rx *rx, ost_xte_display_fn on_display)
{
    rx->on_display = on_display;
}

bool ost_xte_rx_pending(const struct ost_xte_rx *rx)
{
    return rx->wire_used != 0 || rx->state != OST_XTE_IDLE;
}

int ost_xte_rx_finish(struct ost_xte_rx *rx)
{
    if (!rx) return -EINVAL;
    int rc = ost_xte_rx_pending(rx) ? -ENODATA : 0;
    reset(rx);
    return rc;
}

/* A new prepare supersedes an unfinished upload. Never erase a live slot. */
static int prepare(struct ost_xte_rx *rx, const uint8_t *p, size_t len)
{
    if (len != 4 && len != 12 && len != 13) return -EMSGSIZE;
    uint32_t size = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
                    ((uint32_t)p[2] << 8) | p[3];
    if (size < OST_XTEK_HEADER_BYTES || size > sizeof rx->file) return -EMSGSIZE;
    if (len == 13 && p[12] >= OST_MAX_IMAGES) return -EINVAL;
    rx->slot = len == 13 ? p[12] : GALLERY_NONE;
    rx->file_needed = size;
    rx->file_used = 0;
    rx->total_pages = 0;
    rx->next_page = 0;
    rx->state = OST_XTE_RECEIVING;
    return 0;
}

static int receive_page(struct ost_xte_rx *rx, const uint8_t *p, size_t len)
{
    uint8_t total = p[7], index = p[8];
    if (rx->state != OST_XTE_RECEIVING || index >= total || index != rx->next_page ||
        (index && total != rx->total_pages))
        return -EPROTO;

    /* A page may be short, but all remaining pages must fit and be nonempty. */
    size_t payload = len - OST_XTE_PAGE_HEADER;
    size_t remaining = rx->file_needed - rx->file_used;
    if (payload > remaining) return -EMSGSIZE;
    remaining -= payload;
    uint32_t pages_left = (uint32_t)total - index - 1u;
    if (remaining < pages_left || remaining > pages_left * OST_XTE_PAGE_PAYLOAD)
        return -EMSGSIZE;

    memcpy(rx->file + rx->file_used, p + OST_XTE_PAGE_HEADER, payload);
    rx->file_used += payload;
    rx->total_pages = total;
    ++rx->next_page;
    if (pages_left) return 0;

    struct ost_xtek_header header;
    if (ost_xtek_parse_image(rx->file, rx->file_used, &header, rx->frame,
                             sizeof rx->frame) != OST_FRAME_BYTES ||
        !ost_xtek_is_panel_image(&header))
        return -EBADMSG;
    rx->state = OST_XTE_READY;
    return 0;
}

static int confirm(struct ost_xte_rx *rx, const uint8_t *p, size_t len)
{
    if (len != 12) return -EMSGSIZE;
    uint8_t mode = p[0], action = p[1], slot = p[2];
    if (mode < 1 || mode > 5 || slot >= OST_MAX_IMAGES) return -EINVAL;
    if (action != 1 && action != 2) return -ENOTSUP;
    if (rx->state != OST_XTE_READY || (rx->slot != GALLERY_NONE && rx->slot != slot))
        return -EPROTO;
    rx->state = OST_XTE_IDLE;
    int rc = gallery_store_frame(slot, rx->frame, action == 1);
    if (!rc && action == 1 && rx->on_display)
        return rx->on_display(rx->user, slot);
    return rc;
}

static int dispatch(struct ost_xte_rx *rx)
{
    const uint8_t *p = rx->wire;
    size_t checksum = p[3] == XTE_COMMAND ? 5u : 6u;
    unsigned sum = 0;
    for (size_t i = checksum + 1; i < rx->wire_used; ++i)
        sum += p[i];
    if ((uint8_t)sum != p[checksum]) return -EBADMSG;

    if (p[3] == XTE_PAGE) return receive_page(rx, p, rx->wire_used);

    const uint8_t *params = p + COMMAND_HEADER;
    size_t len = rx->wire_used - COMMAND_HEADER;
    switch (p[6]) {
    case OST_XTE_PREPARE:
        return prepare(rx, params, len);
    case OST_XTE_IMAGE_CONFIRM:
        return confirm(rx, params, len);
    default:
        return rx->on_command ? rx->on_command(rx->user, p[6], params, len) : -ENOTSUP;
    }
}

/* Length includes the header. Once known, consume exactly that many bytes:
 * an XTEK image and arbitrary command parameters may also contain "XTE". */
static int receive_byte(struct ost_xte_rx *rx, uint8_t byte)
{
    uint8_t *p = rx->wire;
    if (rx->wire_used >= sizeof rx->wire) return -EMSGSIZE;
    if (rx->wire_used < 3 && byte != (uint8_t)"XTE"[rx->wire_used]) return -EBADMSG;
    p[rx->wire_used++] = byte;
    if (rx->wire_used == 4)
        return byte == XTE_COMMAND || byte == XTE_PAGE ? 0 : -EPROTO;
    if (rx->wire_used == 5 && p[3] == XTE_COMMAND) {
        rx->wire_needed = byte;
        if (rx->wire_needed < COMMAND_HEADER) return -EMSGSIZE;
    } else if (rx->wire_used == 6 && p[3] == XTE_PAGE) {
        rx->wire_needed = ((size_t)p[4] << 8) | p[5];
        if (rx->wire_needed <= OST_XTE_PAGE_HEADER || rx->wire_needed > sizeof rx->wire)
            return -EMSGSIZE;
    }
    if (rx->wire_used != rx->wire_needed) return 0;
    int rc = dispatch(rx);
    rx->wire_used = 0;
    rx->wire_needed = 0;
    return rc;
}

int ost_xte_rx_feed(struct ost_xte_rx *rx, const uint8_t *data, size_t len)
{
    if (!rx) return -EINVAL;
    if (!data && len) {
        reset(rx);
        return -EINVAL;
    }
    for (size_t i = 0; i < len; ++i) {
        int rc = receive_byte(rx, data[i]);
        if (rc) {
            reset(rx);
            return rc;
        }
    }
    return 0;
}
