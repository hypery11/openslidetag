#include "finder.h"

#include <errno.h>
#include <string.h>

static struct finder_state {
    struct finder_port port;
    bool enabled, on_air, lost, owner;
    uint32_t sampled_at, remaining;
    uint8_t id[FINDER_ID_BYTES];
    bool ringing, muted;
    uint32_t ring_start, ring_ms;
} f;

int finder_bind(const struct finder_port *port)
{
    if (!port || !port->now_ms || !port->next_id || !port->publish || !port->buzzer)
        return -EINVAL;
    if (f.enabled || f.on_air || f.ringing) return -EBUSY;
    f = (struct finder_state){.port = *port};
    return 0;
}

/* Flags, then 128-bit Service Data. The UUID is shared by every tag,
 * little-endian 8f9a0002-4b2e-4c1a-9d3f-6f2a1b0c0001. */
static int publish(const uint8_t *id, bool lost, bool renew)
{
    struct finder_advertisement ad = {
        .interval_ms = lost ? FINDER_LOST_MS : FINDER_NEARBY_MS,
        .data = {2, 0x01, 0x04, 27, 0x21,
                 0x01, 0x00, 0x0c, 0x1b, 0x2a, 0x6f, 0x3f, 0x9d,
                 0x1a, 0x4c, 0x2e, 0x4b, 0x02, 0x00, 0x9a, 0x8f,
                 1, lost ? 1 : 0},
    };
    memcpy(ad.data + sizeof ad.data - FINDER_ID_BYTES, id, FINDER_ID_BYTES);
    return f.port.publish(f.port.ctx, &ad, renew);
}

static int silence_radio(void)
{
    if (!f.on_air) return 0;
    int rc = f.port.publish(f.port.ctx, NULL, false);
    if (!rc) f.on_air = false;
    return rc;
}

static int rotate(void)
{
    static const uint8_t zero[FINDER_ID_BYTES] = {0};
    uint8_t next[FINDER_ID_BYTES] = {0};
    int rc = f.port.next_id(f.port.ctx, next);
    if (!rc && (!memcmp(next, zero, sizeof next) || !memcmp(next, f.id, sizeof next)))
        rc = -EBADMSG;
    if (!rc) rc = publish(next, f.lost, true);
    if (rc) {
        /* Do not deliberately keep an expired ID on air. A later tick
         * retries a scheduled rotation without a predictable fallback. */
        int stopped = silence_radio();
        return stopped ? stopped : rc;
    }
    memcpy(f.id, next, sizeof next);
    f.on_air = true;
    f.sampled_at = f.port.now_ms(f.port.ctx);
    f.remaining = FINDER_ROTATION_MS;
    return 0;
}

int finder_adv_start(void)
{
    if (!f.port.publish) return -ENODEV;
    if (f.enabled && f.on_air) return 0;
    int rc = rotate();
    if (!rc) f.enabled = true;
    return rc;
}

int finder_adv_stop(void)
{
    if (!f.port.publish) return -ENODEV;
    f.enabled = false;
    return silence_radio();
}

bool finder_is_lost(void)
{
    return f.lost;
}

int finder_set_lost(bool lost)
{
    if (!f.port.publish) return -ENODEV;
    if (f.lost == lost) return 0;
    if (f.on_air) {
        int rc = publish(f.id, lost, false);
        if (rc) return rc;
    }
    f.lost = lost;
    return 0;
}

/* Account for the interval before changing owner state. Unsigned
 * subtraction covers clock wrap; missed periods require only one new ID. */
static void account_time(uint32_t now)
{
    uint32_t elapsed = now - f.sampled_at;
    f.sampled_at = now;
    if (f.on_air && !f.owner)
        f.remaining = elapsed >= f.remaining ? 0 : f.remaining - elapsed;
}

bool finder_owner_connected(void)
{
    return f.owner;
}

int finder_set_owner_connected(bool connected)
{
    if (!f.port.now_ms) return -ENODEV;
    account_time(f.port.now_ms(f.port.ctx));
    f.owner = connected;
    return connected ? 0 : finder_ring_stop();
}

bool finder_is_ringing(void)
{
    return f.ringing;
}

int finder_ring(uint8_t seconds)
{
    if (!f.port.buzzer) return -ENODEV;
    if (!seconds || seconds > FINDER_MAX_RING_SECONDS) return -EINVAL;
    if (!f.owner || f.muted) return -EACCES;
    if (f.ringing) return -EBUSY;
    int rc = f.port.buzzer(f.port.ctx, true);
    if (rc) return rc;
    f.ringing = true;
    f.ring_start = f.port.now_ms(f.port.ctx);
    f.ring_ms = (uint32_t)seconds * 1000u;
    return 0;
}

int finder_ring_stop(void)
{
    if (!f.port.buzzer) return -ENODEV;
    if (!f.ringing) return 0;
    /* Keep the stop due on every tick if the board rejects it. */
    f.ring_ms = 0;
    int rc = f.port.buzzer(f.port.ctx, false);
    if (!rc) f.ringing = false;
    return rc;
}

int finder_set_muted(bool muted)
{
    if (!f.port.buzzer) return -ENODEV;
    f.muted = muted;
    return muted ? finder_ring_stop() : 0;
}

int finder_tick(void)
{
    if (!f.port.now_ms) return -ENODEV;
    uint32_t now = f.port.now_ms(f.port.ctx);
    account_time(now);
    int sound = 0, radio = 0;
    if (f.ringing && now - f.ring_start >= f.ring_ms)
        sound = finder_ring_stop();
    if (!f.enabled) radio = silence_radio();
    else if (!f.owner && (!f.on_air || !f.remaining)) radio = rotate();
    return sound ? sound : radio;
}
