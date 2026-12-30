#pragma once
#include "ble_proto.h"
#include "flash_port.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* OSG1 partition: two independent index pages and one spare frame. */
#define GALLERY_STRIDE \
    (((OST_FRAME_BYTES + OST_FLASH_PAGE_BYTES - 1u) / OST_FLASH_PAGE_BYTES) * OST_FLASH_PAGE_BYTES)
#define GALLERY_FLASH_BYTES (2u * OST_FLASH_PAGE_BYTES + (OST_MAX_IMAGES + 1u) * GALLERY_STRIDE)

/* Host flash simulator. Open a new/empty file or an existing gallery.
 * One writer, serialized calls. All int operations return 0 or -errno. */
int gallery_open(const char *path);
/* Mount a dedicated partition. Only a fully erased area is initialized.
 * The port is copied; its context must remain valid through gallery_close. */
int gallery_open_flash(const struct ost_flash_port *port);
void gallery_close(void);

/* Slots are 0..OST_MAX_IMAGES-1. Supply OST_FRAME_BYTES of packed pixels
 * and their CRC-32/ISO-HDLC (zlib.crc32), not the XTEK header checksum.
 * Only use the output of gallery_load() when it returns success. */
int gallery_save(uint8_t index, const uint8_t *frame_28800, uint32_t crc32);
int gallery_load(uint8_t index, uint8_t *out_28800);

/* For a validated image from a transport without a frame CRC. Compute the
 * storage CRC locally and verify it on readback before promotion. If select
 * is false, preserve the current slot unless the gallery was empty. */
int gallery_store_frame(uint8_t index, const uint8_t *frame_28800, bool select);

/* Streaming equivalent of gallery_save(). Only one upload may be active.
 * Append chunks in order. The old frame stays visible until promotion.
 * Abort, close, a failed write or any promotion attempt ends the upload. */
int gallery_stage_begin(uint8_t index, uint32_t crc32);
int gallery_stage_write(const uint8_t *data, size_t len);
int gallery_promote(void);
void gallery_abort(void);

/* gallery_save() selects the promoted slot. An empty or closed gallery has no current slot. */
#define GALLERY_NONE UINT8_MAX
int gallery_delete(uint8_t index);
uint8_t gallery_count(void);
uint8_t gallery_current(void);
int gallery_show_next(void); /* double-press action */
