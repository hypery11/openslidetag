#include "finder.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do {                                                    \
    if (!(expr)) {                                                         \
        fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #expr);  \
        exit(EXIT_FAILURE);                                                \
    }                                                                      \
} while (0)

struct radio {
    uint32_t now;
    unsigned ids, updates, stops;
    bool renew_address, sound;
    int random_error, radio_error, stop_error, buzzer_error;
    bool repeat;
    struct finder_advertisement last;
};

static struct radio radio;

static uint32_t now_ms(void *ctx)
{
    return ((struct radio *)ctx)->now;
}

/* Predictable test bytes only. Production IDs come from the board adapter. */
static int next_id(void *ctx, uint8_t *out)
{
    struct radio *r = ctx;
    if (r->random_error) return r->random_error;
    if (r->repeat) {
        memcpy(out, r->last.data + 23, FINDER_ID_BYTES);
        return 0;
    }
    ++r->ids;
    for (size_t i = 0; i < FINDER_ID_BYTES; ++i)
        out[i] = (uint8_t)(16 * r->ids + i);
    return 0;
}

static int publish(void *ctx, const struct finder_advertisement *ad, bool renew)
{
    struct radio *r = ctx;
    if (!ad) {
        if (r->stop_error) return r->stop_error;
        ++r->stops;
        return 0;
    }
    if (r->radio_error) return r->radio_error;
    r->last = *ad;
    r->renew_address = renew;
    ++r->updates;
    return 0;
}

static int buzzer(void *ctx, bool enabled)
{
    struct radio *r = ctx;
    if (r->buzzer_error) return r->buzzer_error;
    r->sound = enabled;
    return 0;
}

static const struct finder_port port = {
    .ctx = &radio, .now_ms = now_ms, .next_id = next_id,
    .publish = publish, .buzzer = buzzer,
};

static void test_unbound(void)
{
    CHECK(finder_bind(NULL) == -EINVAL);
    struct finder_port missing[] = {port, port, port, port};
    missing[0].next_id = NULL;
    missing[1].now_ms = NULL;
    missing[2].publish = NULL;
    missing[3].buzzer = NULL;
    for (size_t i = 0; i < sizeof missing / sizeof missing[0]; ++i)
        CHECK(finder_bind(&missing[i]) == -EINVAL);
    CHECK(finder_adv_start() == -ENODEV && finder_adv_stop() == -ENODEV);
    CHECK(finder_set_owner_connected(true) == -ENODEV && finder_set_lost(true) == -ENODEV);
    CHECK(finder_tick() == -ENODEV && finder_set_muted(true) == -ENODEV);
    CHECK(finder_ring(3) == -ENODEV && finder_ring_stop() == -ENODEV);
}

static void test_advertisements(void)
{
    const uint8_t nearby[] = {
        0x02, 0x01, 0x04, 0x1b, 0x21,
        0x01, 0x00, 0x0c, 0x1b, 0x2a, 0x6f, 0x3f, 0x9d,
        0x1a, 0x4c, 0x2e, 0x4b, 0x02, 0x00, 0x9a, 0x8f,
        0x01, 0x00, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    };
    CHECK(finder_bind(&port) == 0);
    radio.repeat = true; /* first candidate is all zero */
    CHECK(finder_adv_start() == -EBADMSG && radio.updates == 0);
    radio.repeat = false;
    CHECK(finder_adv_start() == 0 && finder_adv_start() == 0);
    CHECK(radio.updates == 1 && radio.ids == 1 && radio.renew_address);
    CHECK(radio.last.interval_ms == 1000 && sizeof radio.last.data == 31);
    CHECK(!memcmp(radio.last.data, nearby, sizeof nearby));

    radio.now = 600000;
    CHECK(finder_set_lost(true) == 0 && finder_set_lost(true) == 0);
    CHECK(radio.updates == 2 && radio.ids == 1 && !radio.renew_address);
    CHECK(radio.last.interval_ms == 250 && radio.last.data[22] == 1);
    CHECK(!memcmp(radio.last.data, nearby, 22));
    CHECK(!memcmp(radio.last.data + 23, nearby + 23, 8));

    radio.now = 899999;
    CHECK(finder_tick() == 0 && radio.updates == 2);
    ++radio.now;
    CHECK(finder_tick() == 0 && radio.updates == 3 && radio.ids == 2);
    CHECK(radio.last.data[23] == 0x20 && radio.renew_address);
    CHECK(radio.last.interval_ms == 250 && radio.last.data[22] == 1);
    CHECK(finder_set_lost(false) == 0 && radio.last.interval_ms == 1000);
    CHECK(finder_adv_stop() == 0 && finder_adv_stop() == 0 && radio.stops == 1);
    radio.now += 1800000;
    CHECK(finder_tick() == 0 && radio.updates == 4);
}

static void setup(void)
{
    memset(&radio, 0, sizeof radio);
    radio.now = UINT32_MAX - 9000;
    CHECK(finder_bind(&port) == 0);
    CHECK(finder_adv_start() == 0);
    CHECK(finder_bind(&port) == -EBUSY);
}

static void test_pause(void)
{
    setup();
    radio.now += FINDER_ROTATION_MS - 3000;
    CHECK(finder_set_owner_connected(true) == 0);
    radio.now += 2 * FINDER_ROTATION_MS;
    CHECK(finder_tick() == 0 && finder_set_owner_connected(true) == 0);
    CHECK(finder_set_lost(true) == 0 && radio.ids == 1);
    radio.now += 40000;
    CHECK(finder_set_owner_connected(false) == 0);
    radio.now += 2999;
    CHECK(finder_tick() == 0 && radio.ids == 1);
    ++radio.now;
    CHECK(finder_tick() == 0 && radio.ids == 2 && radio.last.data[23] == 0x20);
    radio.now += 5 * FINDER_ROTATION_MS;
    CHECK(finder_tick() == 0 && radio.ids == 3); /* no burst of stale advertisements */
    CHECK(finder_adv_stop() == 0 && finder_adv_start() == 0 && radio.ids == 4);
    CHECK(finder_adv_stop() == 0);
}

static void test_failures(void)
{
    setup();
    radio.radio_error = -EIO;
    CHECK(finder_set_lost(true) == -EIO && radio.last.data[22] == 0);
    radio.radio_error = 0;
    CHECK(finder_set_lost(true) == 0 && radio.last.data[22] == 1);
    radio.now += FINDER_ROTATION_MS;
    radio.random_error = -EAGAIN;
    CHECK(finder_tick() == -EAGAIN && radio.stops == 1);
    CHECK(finder_adv_start() == -EAGAIN && radio.stops == 1);
    radio.random_error = 0;
    CHECK(finder_tick() == 0 && radio.ids == 2);
    radio.now += FINDER_ROTATION_MS;
    radio.repeat = true;
    CHECK(finder_tick() == -EBADMSG && radio.stops == 2);
    radio.repeat = false;
    CHECK(finder_tick() == 0 && radio.ids == 3);
    radio.now += FINDER_ROTATION_MS;
    radio.radio_error = -EAGAIN;
    radio.stop_error = -EIO;
    CHECK(finder_tick() == -EIO);
    radio.radio_error = 0;
    radio.stop_error = 0;
    CHECK(finder_tick() == 0 && radio.renew_address);
    radio.stop_error = -EIO;
    CHECK(finder_adv_stop() == -EIO);
    CHECK(finder_bind(&port) == -EBUSY);
    radio.stop_error = 0;
    CHECK(finder_tick() == 0 && radio.stops == 3);
}

static void test_ring(void)
{
    setup();
    CHECK(finder_ring(3) == -EACCES && !radio.sound);
    CHECK(finder_set_owner_connected(true) == 0);
    CHECK(finder_ring(0) == -EINVAL && finder_ring(31) == -EINVAL);
    CHECK(finder_ring(30) == 0 && radio.sound && finder_is_ringing());
    CHECK(finder_adv_stop() == 0 && finder_bind(&port) == -EBUSY);
    CHECK(finder_set_lost(true) == 0 && radio.updates == 1);
    radio.now += 29999;
    CHECK(finder_tick() == 0 && radio.sound && finder_ring(3) == -EBUSY);
    ++radio.now;
    CHECK(finder_tick() == 0 && !radio.sound && !finder_is_ringing());
    CHECK(finder_ring(3) == 0 && finder_set_muted(true) == 0 && !radio.sound);
    CHECK(finder_ring(1) == -EACCES && finder_set_muted(false) == 0);
    CHECK(finder_ring(1) == 0 && finder_ring_stop() == 0 && !radio.sound);
    radio.buzzer_error = -EIO;
    CHECK(finder_ring(5) == -EIO && !finder_is_ringing());
    radio.buzzer_error = 0;
    CHECK(finder_ring(5) == 0);
    radio.buzzer_error = -EIO;
    CHECK(finder_ring_stop() == -EIO && finder_tick() == -EIO);
    radio.buzzer_error = 0;
    CHECK(finder_tick() == 0 && !radio.sound);
    CHECK(finder_ring(1) == 0);
    radio.buzzer_error = -EIO;
    CHECK(finder_set_owner_connected(false) == -EIO && radio.sound);
    radio.buzzer_error = 0;
    CHECK(finder_tick() == 0 && !radio.sound);
    CHECK(finder_adv_stop() == 0);
}

int main(void)
{
    test_unbound();
    test_advertisements();
    test_pause();
    test_failures();
    test_ring();
    puts("Finder: payload, intervals, rotation, owner pause, failures and ringing OK");
    return 0;
}
