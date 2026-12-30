#pragma once

#include <stddef.h>

/* Bounded, partition-relative storage used by the gallery. Return 0 or
 * -errno. read() accepts any byte range. write() takes aligned offsets
 * and lengths, but src may be unaligned. erase() takes whole erase pages.
 * A NULL sync means writes are synchronous. A NULL close leaves the port
 * owned by the caller, which must keep ctx alive until gallery_close(). */
#define OST_FLASH_WORD_BYTES 4u
#define OST_FLASH_PAGE_BYTES 4096u

struct ost_flash_port {
    void *ctx;
    size_t size;
    int (*read)(void *ctx, size_t offset, void *dst, size_t len);
    int (*write)(void *ctx, size_t offset, const void *src, size_t len);
    int (*erase)(void *ctx, size_t offset, size_t len);
    int (*sync)(void *ctx);
    void (*close)(void *ctx);
};
