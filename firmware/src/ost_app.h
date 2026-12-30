#pragma once
#include "epd_spectra6.h"
#include "finder.h"
#include "flash_port.h"

#include <stddef.h>
#include <stdint.h>

#define OST_APP_RX_TIMEOUT_MS 30000u

enum ost_app_state {
    OST_APP_IDLE,
    OST_APP_RECEIVING,
    OST_APP_REFRESHING,
    OST_APP_FINDING,
};

enum ost_event_type {
    OST_EV_TICK,       /* service timers and run a queued blocking refresh */
    OST_EV_OWNER,      /* value 1 only after the board verifies the owner, 0 on disconnect */
    OST_EV_BLE,        /* data and len are one arbitrary XTE fragment */
    OST_EV_LOST,       /* value 1 = lost, 0 = nearby */
    OST_EV_RING,       /* value = seconds, owner only */
    OST_EV_STOP_RING,  /* local button or owner */
    OST_EV_MUTE,       /* value 1 = muted, 0 = unmuted */
    OST_EV_REFRESH,    /* redraw the current gallery slot */
    OST_EV_NEXT,       /* select the next stored image and queue a redraw */
};

struct ost_event {
    enum ost_event_type type;
    uint8_t value;
    const uint8_t *data;
    size_t len;
};

/* One tag. Serialize calls on a worker, outside interrupts and BLE callbacks.
 * Adapter contexts remain valid until shutdown. No event data is retained.
 * Dispatch TICK regularly, including while connected or in lost mode. */
int ost_app_init(const char *gallery_path, const struct epd_bus *panel,
                 const struct finder_port *finder);
/* Board entry point, with a dedicated partition instead of a POSIX file. */
int ost_app_init_flash(const struct ost_flash_port *storage, const struct epd_bus *panel,
                       const struct finder_port *finder);
int ost_app_dispatch(struct ost_event event);
enum ost_app_state ost_app_state(void);
int ost_app_shutdown(void);
