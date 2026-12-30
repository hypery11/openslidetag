/* Waveshare 1.54" e-Paper (E), 4-wire SPI. Panel-specific command and
 * timing references are linked from firmware/README.md. Waveforms are in OTP. */
#include "epd_spectra6.h"
#include "ble_proto.h"

#include <errno.h>

_Static_assert(OST_IMG_W == 240 && OST_IMG_H == 240 &&
               OST_FRAME_BYTES == OST_IMG_W * OST_IMG_H / 2,
               "1.54-inch (E) needs a 240x240 packed frame");

enum phase { UNBOUND, NEEDS_INIT, READY, ASLEEP, INITIALIZING, WRITING, REFRESHING, SLEEPING };
enum { POLL_MS = 10, SETTLE_MS = 20 };

static struct epd_bus bus;
static enum phase state;

static bool in_progress(void)
{
    return state == INITIALIZING || state == WRITING || state == REFRESHING || state == SLEEPING;
}

int epd_bind_bus(const struct epd_bus *adapter)
{
    if (in_progress()) return -EBUSY;
    if (!adapter || !adapter->write || !adapter->set_reset || !adapter->read_busy ||
        !adapter->now_ms || !adapter->delay_ms)
        return -EINVAL;
    bus = *adapter;
    state = NEEDS_INIT;
    return 0;
}

static int busy_pin(void)
{
    int level = bus.read_busy(bus.ctx);
    if (level < 0) return level;
    if (level > 1) return -EIO;
    return level == bus.busy_active_high;
}

bool epd_is_busy(void)
{
    if (state == UNBOUND || state == ASLEEP) return false;
    return in_progress() || busy_pin() != 0;
}

/* Confirm idle after settling, in case BUSY asserted just after a command.
 * Unsigned elapsed time tolerates a wrapping tick. Also count requested
 * delays so that even a stalled board clock cannot trap the caller here. */
static int wait_ready(uint32_t timeout)
{
    uint32_t start = bus.now_ms(bus.ctx);
    uint32_t slept = 0;
    for (;;) {
        int busy = busy_pin();
        if (busy < 0) return busy;
        uint32_t elapsed = bus.now_ms(bus.ctx) - start;
        if (elapsed < slept) elapsed = slept;
        if (elapsed > timeout) break;
        if (!busy) {
            bus.delay_ms(bus.ctx, SETTLE_MS);
            slept += SETTLE_MS;
            int check = busy_pin();
            if (check <= 0) return check;
            continue;
        }
        if (elapsed == timeout) break;
        uint32_t left = timeout - elapsed;
        uint32_t step = left < POLL_MS ? left : POLL_MS;
        bus.delay_ms(bus.ctx, step);
        slept += step;
    }
    return -ETIMEDOUT;
}

static int command(uint8_t opcode, const uint8_t *data, size_t len)
{
    int rc = bus.write(bus.ctx, false, &opcode, 1);
    if (rc || !len) return rc;
    return bus.write(bus.ctx, true, data, len);
}

static int finish(int rc, enum phase next)
{
    state = rc ? NEEDS_INIT : next;
    return rc;
}

int epd_init(void)
{
    if (state == UNBOUND) return -ENODEV;
    if (in_progress()) return -EBUSY;
    state = INITIALIZING;
    int rc = bus.set_reset(bus.ctx, false);
    if (!rc) {
        bus.delay_ms(bus.ctx, 20);
        rc = bus.set_reset(bus.ctx, true);
    }
    if (!rc) {
        bus.delay_ms(bus.ctx, 20);
        rc = wait_ready(EPD_READY_TIMEOUT_MS);
    }
    if (!rc) {
        bus.delay_ms(bus.ctx, 10);
        rc = wait_ready(EPD_READY_TIMEOUT_MS);
    }
    const uint8_t init = 0x01;
    if (!rc) rc = command(0xe9, &init, 1);
    return finish(rc, READY);
}

static bool valid_color(unsigned index)
{
    return index <= 6 && index != 4;
}

static int refresh(void)
{
    /* The frame goes to RAM before applying panel drive voltages. Do not
     * issue the next command while the previous power/refresh step is busy. */
    const uint8_t zero = 0;
    int rc = command(0x04, NULL, 0); /* power on */
    if (!rc) rc = wait_ready(EPD_READY_TIMEOUT_MS);
    if (!rc) {
        bus.delay_ms(bus.ctx, 10);
        rc = command(0x12, &zero, 1); /* full refresh */
    }
    if (!rc) {
        bus.delay_ms(bus.ctx, 10);
        rc = wait_ready(EPD_REFRESH_TIMEOUT_MS);
    }
    if (!rc) rc = command(0x02, &zero, 1); /* power off */
    if (!rc) rc = wait_ready(EPD_READY_TIMEOUT_MS);
    if (!rc) bus.delay_ms(bus.ctx, 20);
    return rc;
}

int epd_display_frame(const uint8_t *frame)
{
    if (state == UNBOUND) return -ENODEV;
    if (in_progress()) return -EBUSY;
    if (state != READY) return -EPIPE;
    if (!frame) return -EINVAL;
    /* XT and this panel share nibble order and palette. Check both pixels
     * before touching RAM, then send the caller's buffer without a copy. */
    for (size_t i = 0; i < OST_FRAME_BYTES; ++i)
        if (!valid_color(frame[i] >> 4) || !valid_color(frame[i] & 0x0fu))
            return -EINVAL;

    state = WRITING;
    int rc = wait_ready(EPD_READY_TIMEOUT_MS);
    if (!rc) rc = command(0x10, frame, OST_FRAME_BYTES);
    if (!rc) rc = wait_ready(EPD_READY_TIMEOUT_MS);
    if (!rc) {
        state = REFRESHING;
        rc = refresh();
    }
    return finish(rc, READY);
}

int epd_sleep(void)
{
    if (state == UNBOUND) return -ENODEV;
    if (in_progress()) return -EBUSY;
    if (state == ASLEEP) return 0;
    if (state != READY) return -EPIPE;
    state = SLEEPING;
    int rc = wait_ready(EPD_READY_TIMEOUT_MS);
    const uint8_t key = 0xa5;
    if (!rc) rc = command(0x07, &key, 1);
    return finish(rc, ASLEEP);
}
