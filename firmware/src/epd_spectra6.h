#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Host and board adapters for the Waveshare 1.54" e-Paper (E).
 * Configure 4-wire SPI mode 0, MSB first. write() drives D/C (false =
 * command, true = data) and CS, and finishes all bytes before returning.
 * It may split the buffer into hardware-sized transfers. set_reset() and
 * read_busy() use raw pin levels. Return 0 or -errno for writes, 0/1 or
 * -errno for reads. now_ms() is monotonic modulo 2^32. */
struct epd_bus {
    void *ctx;
    int (*write)(void *ctx, bool data, const uint8_t *bytes, size_t len);
    int (*set_reset)(void *ctx, bool high);
    int (*read_busy)(void *ctx);
    uint32_t (*now_ms)(void *ctx);
    void (*delay_ms)(void *ctx, uint32_t ms);
    bool busy_active_high; /* default false, as in Waveshare's module examples */
};

/* Per-wait driver limits, including independent waits for power on/off. */
#define EPD_READY_TIMEOUT_MS 5000u
#define EPD_REFRESH_TIMEOUT_MS 60000u

/* One display, serialized calls. Binding copies the adapter, not its context.
 * Keep ctx alive until rebinding. Call epd_init() after binding, sleep or
 * an I/O error (including -ETIMEDOUT). int operations return 0 or -errno. */
int epd_bind_bus(const struct epd_bus *bus);
int epd_init(void);
/* Blocking full refresh. Provide exactly 28,800 bytes of packed 240x240
 * pixels. High nibble first, codes 0, 1, 2, 3, 5, 6 as in xtek.h. */
int epd_display_frame(const uint8_t *frame_28800);
int epd_sleep(void);
/* True during a transaction, on an asserted BUSY pin or a GPIO read error. */
bool epd_is_busy(void);
