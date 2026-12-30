#pragma once
#include <stdbool.h>
#include <stdint.h>

/* OpenSlideTag's own non-connectable BLE advertisement. */
#define FINDER_ID_BYTES 8u
#define FINDER_ADV_BYTES 31u
#define FINDER_ROTATION_MS (15u * 60u * 1000u)
#define FINDER_NEARBY_MS 1000u
#define FINDER_LOST_MS 250u
#define FINDER_MAX_RING_SECONDS 30u

struct finder_advertisement {
    uint16_t interval_ms;
    uint8_t data[FINDER_ADV_BYTES];
};

/* One serialized instance. All int callbacks return 0 or -errno.
 * now_ms is monotonic modulo 2^32. Supply fresh unpredictable IDs from
 * the board, never a serial number, MAC, clock or counter. publish() must
 * copy data synchronously, request a private address change on renewal,
 * and stop advertising on NULL. A failed update keeps the previous setting. */
struct finder_port {
    void *ctx;
    uint32_t (*now_ms)(void *ctx);
    int (*next_id)(void *ctx, uint8_t out[FINDER_ID_BYTES]);
    int (*publish)(void *ctx, const struct finder_advertisement *ad, bool renew_address);
    int (*buzzer)(void *ctx, bool enabled);
};

int finder_bind(const struct finder_port *port);
int finder_adv_start(void);
int finder_adv_stop(void);
int finder_set_lost(bool lost);
bool finder_is_lost(void);
int finder_set_owner_connected(bool connected);
bool finder_owner_connected(void);
int finder_tick(void);
int finder_set_muted(bool muted);
bool finder_is_ringing(void);
int finder_ring(uint8_t seconds); /* buzzer, respects mute + auto-stop */
int finder_ring_stop(void);
