#include "ost_app.h"
#include "ble_proto.h"
#include "gallery.h"

#include <errno.h>

/* The receiver may consume several commands in a single BLE write. Keep a
 * snapshot of the last requested display, even if a save-only command then
 * replaces the same slot. Never issue a panel transfer inside the parser. */
static struct {
    struct ost_xte_rx rx;
    uint8_t display[OST_FRAME_BYTES];
    uint32_t (*now_ms)(void *);
    void *clock;
    uint32_t last_byte;
    bool running, dispatching, redraw, ring_request;
} app;

enum ost_app_state ost_app_state(void)
{
    if (!app.running) return OST_APP_IDLE;
    if (ost_xte_rx_pending(&app.rx)) return OST_APP_RECEIVING;
    if (app.redraw) return OST_APP_REFRESHING;
    if (finder_is_lost() || finder_is_ringing()) return OST_APP_FINDING;
    return OST_APP_IDLE;
}

static int queue_display(void *user, uint8_t slot)
{
    (void)user;
    if (slot == GALLERY_NONE) return -ENOENT;
    int rc = gallery_load(slot, app.display);
    app.redraw = rc == 0;
    return rc;
}

static int control(void *user, uint8_t opcode, const uint8_t *params, size_t len)
{
    (void)params;
    if (opcode == 0x13 && !len) return queue_display(user, gallery_current());
    if (opcode == 0x1a && !len) {
        app.ring_request = true; /* web sender's short ring */
        return 0;
    }
    return -ENOTSUP;
}

static int start(const struct epd_bus *panel, const struct finder_port *port)
{
    int rc = epd_bind_bus(panel);
    if (!rc) rc = finder_bind(port);
    if (!rc) rc = finder_adv_start();
    if (rc) {
        gallery_close();
        return rc;
    }
    ost_xte_rx_init(&app.rx, control, NULL);
    ost_xte_rx_set_display(&app.rx, queue_display);
    app.now_ms = port->now_ms;
    app.clock = port->ctx;
    app.redraw = false;
    app.running = true;
    return 0;
}

int ost_app_init(const char *path, const struct epd_bus *panel, const struct finder_port *port)
{
    if (app.running) return -EBUSY;
    int rc = gallery_open(path);
    return rc ? rc : start(panel, port);
}

int ost_app_init_flash(const struct ost_flash_port *storage, const struct epd_bus *panel,
                       const struct finder_port *port)
{
    if (app.running) return -EBUSY;
    int rc = gallery_open_flash(storage);
    return rc ? rc : start(panel, port);
}

static bool image_active(void)
{
    return app.redraw || ost_xte_rx_pending(&app.rx);
}

static int receive(const uint8_t *data, size_t len)
{
    if (!finder_owner_connected()) return -EACCES;
    if (ost_app_state() == OST_APP_REFRESHING || finder_is_ringing()) return -EBUSY;
    app.ring_request = false;
    int rc = ost_xte_rx_feed(&app.rx, data, len);
    if (rc) return rc;
    if (len) app.last_byte = app.now_ms(app.clock);
    if (app.ring_request) return image_active() ? -EBUSY : finder_ring(3);
    return 0;
}

static int tick(void)
{
    int timer_rc = finder_tick();
    if (ost_xte_rx_pending(&app.rx) &&
        app.now_ms(app.clock) - app.last_byte >= OST_APP_RX_TIMEOUT_MS) {
        ost_xte_rx_finish(&app.rx);
        return -ETIMEDOUT;
    }
    if (ost_app_state() != OST_APP_REFRESHING) return timer_rc;

    /* A radio failure must not stall an already committed image. */
    int rc = epd_init();
    if (!rc) {
        rc = epd_display_frame(app.display);
        int sleep_rc = epd_sleep();
        if (!rc) rc = sleep_rc;
    }
    app.redraw = false; /* keep the committed slot, retry only on request */
    if (!timer_rc) timer_rc = finder_tick();
    return rc ? rc : timer_rc;
}

static int handle(struct ost_event event)
{
    switch (event.type) {
    case OST_EV_TICK:
        return tick();
    case OST_EV_OWNER: {
        if (event.value > 1) return -EINVAL;
        int rc = finder_set_owner_connected(event.value != 0);
        int end = event.value ? 0 : ost_xte_rx_finish(&app.rx);
        return rc ? rc : end;
    }
    case OST_EV_BLE:
        return receive(event.data, event.len);
    case OST_EV_LOST:
        if (event.value > 1) return -EINVAL;
        return finder_set_lost(event.value != 0);
    case OST_EV_RING:
        return image_active() ? -EBUSY : finder_ring(event.value);
    case OST_EV_STOP_RING:
        return finder_ring_stop();
    case OST_EV_MUTE:
        if (event.value > 1) return -EINVAL;
        return finder_set_muted(event.value != 0);
    case OST_EV_NEXT:
    case OST_EV_REFRESH:
        if (image_active() || finder_is_ringing()) return -EBUSY;
        if (event.type == OST_EV_NEXT) {
            int rc = gallery_show_next();
            if (rc) return rc;
        }
        return queue_display(NULL, gallery_current());
    }
    return -EINVAL;
}

int ost_app_dispatch(struct ost_event event)
{
    if (!app.running) return -ENODEV;
    if (app.dispatching) return -EBUSY;
    app.dispatching = true;
    int rc = handle(event);
    app.dispatching = false;
    return rc;
}

int ost_app_shutdown(void)
{
    if (!app.running) return 0;
    if (app.dispatching) return -EBUSY;
    int sound = finder_set_owner_connected(false);
    int radio = finder_adv_stop();
    ost_xte_rx_finish(&app.rx);
    if (sound || radio) return sound ? sound : radio;
    gallery_close();
    app.running = false;
    return 0;
}
