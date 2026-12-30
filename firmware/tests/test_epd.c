#include "epd_spectra6.h"
#include "ble_proto.h"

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

/* Capture D/C transitions and concatenate data for each command. A DMA
 * adapter may split a long transfer without changing the wire format. */
struct command {
    uint8_t opcode;
    uint32_t at;
    size_t offset, len;
};

struct mock_spi {
    struct command log[16];
    uint8_t data[28800 + 16];
    size_t commands, used;
    uint32_t now, reset_at, busy_at, busy_ms, assert_delay;
    uint32_t after_reset, after_command[256], scheduler_lag;
    bool reset_low, active_high, frozen_clock;
    unsigned resets, reads, writes;
    unsigned fail_write;
    int read_error, reset_error;
};

static struct mock_spi mock;
static uint8_t frame[OST_FRAME_BYTES];

static void hold_busy(struct mock_spi *m, uint32_t ms)
{
    m->busy_at = m->now;
    m->busy_ms = ms;
}

static bool asserted(const struct mock_spi *m)
{
    uint32_t elapsed = m->now - m->busy_at;
    return elapsed >= m->assert_delay && elapsed - m->assert_delay < m->busy_ms;
}

static int spi_write(void *ctx, bool data, const uint8_t *bytes, size_t len)
{
    struct mock_spi *m = ctx;
    CHECK(bytes && len && !m->reset_low && !asserted(m));
    CHECK(epd_is_busy()); /* an active SPI transfer owns the driver */
    if (++m->writes == m->fail_write) return -EIO;
    if (!data) {
        CHECK(len == 1 && m->commands < sizeof m->log / sizeof m->log[0]);
        m->log[m->commands++] = (struct command){bytes[0], m->now, m->used, 0};
        if (bytes[0] == 0x04) hold_busy(m, m->after_command[0x04]);
    } else {
        CHECK(m->commands && len <= sizeof m->data - m->used);
        memcpy(m->data + m->used, bytes, len);
        struct command *cmd = &m->log[m->commands - 1];
        cmd->len += len;
        m->used += len;
        if (cmd->opcode == 0x10 || cmd->opcode == 0x12 || cmd->opcode == 0x02)
            hold_busy(m, m->after_command[cmd->opcode]);
    }
    return 0;
}

static int set_reset(void *ctx, bool high)
{
    struct mock_spi *m = ctx;
    if (m->reset_error) return m->reset_error;
    if (!high) {
        m->reset_low = true;
        m->reset_at = m->now;
    } else {
        CHECK(m->reset_low && m->now - m->reset_at >= 20);
        m->reset_low = false;
        ++m->resets;
        hold_busy(m, m->after_reset);
    }
    return 0;
}

static int read_busy(void *ctx)
{
    struct mock_spi *m = ctx;
    CHECK(++m->reads < 10000); /* a broken loop must fail instead of hanging */
    if (m->read_error) return m->read_error;
    return asserted(m) == m->active_high;
}

static uint32_t now_ms(void *ctx)
{
    struct mock_spi *m = ctx;
    return m->frozen_clock ? 0 : m->now;
}

static void delay_ms(void *ctx, uint32_t ms)
{
    struct mock_spi *m = ctx;
    CHECK(ms > 0);
    m->now += ms + m->scheduler_lag;
}

static const struct epd_bus bus = {
    .ctx = &mock, .write = spi_write, .set_reset = set_reset,
    .read_busy = read_busy, .now_ms = now_ms, .delay_ms = delay_ms,
};

static void setup(bool active_high)
{
    memset(&mock, 0, sizeof mock);
    mock.active_high = active_high;
    struct epd_bus adapter = bus;
    adapter.busy_active_high = active_high;
    CHECK(epd_bind_bus(&adapter) == 0);
}

static void expect(size_t n, uint8_t opcode, int param)
{
    CHECK(n < mock.commands);
    const struct command *cmd = &mock.log[n];
    CHECK(cmd->opcode == opcode);
    CHECK(cmd->len == (param < 0 ? 0u : 1u));
    if (param >= 0) CHECK(mock.data[cmd->offset] == param);
}

static void test_init_and_sleep(void)
{
    CHECK(epd_init() == -ENODEV);
    CHECK(epd_display_frame(frame) == -ENODEV);
    CHECK(epd_sleep() == -ENODEV && !epd_is_busy());
    CHECK(epd_bind_bus(NULL) == -EINVAL);
    struct epd_bus incomplete[5] = {bus, bus, bus, bus, bus};
    incomplete[0].write = NULL;
    incomplete[1].set_reset = NULL;
    incomplete[2].read_busy = NULL;
    incomplete[3].now_ms = NULL;
    incomplete[4].delay_ms = NULL;
    for (size_t i = 0; i < 5; ++i)
        CHECK(epd_bind_bus(&incomplete[i]) == -EINVAL);
    setup(false);
    CHECK(epd_sleep() == -EPIPE);
    CHECK(mock.commands == 0);
    CHECK(epd_init() == 0);
    CHECK(mock.resets == 1 && mock.commands == 1);
    CHECK(mock.log[0].at >= 90);
    expect(0, 0xe9, 0x01);
    CHECK(!epd_is_busy());
    CHECK(epd_sleep() == 0);
    expect(1, 0x07, 0xa5);
    CHECK(!epd_is_busy());
    CHECK(epd_sleep() == 0 && mock.commands == 2);
    CHECK(epd_display_frame(frame) == -EPIPE && mock.commands == 2);
    CHECK(epd_init() == 0 && mock.resets == 2);
    expect(2, 0xe9, 0x01);
}

static void test_display(bool active_high)
{
    setup(active_high);
    mock.after_reset = 60;
    mock.after_command[0x10] = 30;
    mock.after_command[0x04] = 45;
    mock.after_command[0x12] = 27000;
    mock.after_command[0x02] = 75;
    CHECK(epd_display_frame(frame) == -EPIPE);
    CHECK(epd_init() == 0);
    hold_busy(&mock, 35);
    CHECK(epd_is_busy());
    uint32_t before = mock.now;
    CHECK(epd_display_frame(frame) == 0);
    CHECK(!epd_is_busy() && mock.commands == 5);
    CHECK(mock.log[1].at - before >= 35);
    CHECK(mock.log[2].at - mock.log[1].at >= 30);
    CHECK(mock.log[3].at - mock.log[2].at >= 45);
    CHECK(mock.log[4].at - mock.log[3].at >= 27000);
    CHECK(mock.now - mock.log[4].at >= 75);
    CHECK(epd_sleep() == 0 && mock.commands == 6);

    expect(0, 0xe9, 0x01);
    const struct command *write = &mock.log[1];
    CHECK(write->opcode == 0x10 && write->len == 28800);
    CHECK(memcmp(mock.data + write->offset, frame, sizeof frame) == 0);
    expect(2, 0x04, -1);
    expect(3, 0x12, 0x00);
    expect(4, 0x02, 0x00);
    expect(5, 0x07, 0xa5);
    CHECK(mock.used == 28804); /* frame plus four command parameters */
}

static void check_recovery(size_t count)
{
    CHECK(epd_is_busy());
    CHECK(epd_display_frame(frame) == -EPIPE);
    CHECK(epd_sleep() == -EPIPE);
    CHECK(mock.commands == count);
    mock.after_reset = 0;
    CHECK(epd_init() == 0);
    expect(count, 0xe9, 0x01);
    CHECK(epd_sleep() == 0);
    expect(count + 1, 0x07, 0xa5);
}

static void test_timeouts(void)
{
    setup(false);
    mock.after_reset = UINT32_MAX;
    CHECK(epd_init() == -ETIMEDOUT);
    CHECK(mock.now == 40 + EPD_READY_TIMEOUT_MS);
    check_recovery(0);

    setup(true);
    CHECK(epd_init() == 0);
    uint32_t start = mock.now;
    hold_busy(&mock, UINT32_MAX);
    CHECK(epd_display_frame(frame) == -ETIMEDOUT);
    CHECK(mock.now - start == EPD_READY_TIMEOUT_MS);
    check_recovery(1);

    /* Stop at the offending command. Never issue power-off or sleep over
     * an asserted BUSY line, even if the refresh took too long. */
    const uint8_t stages[] = {0x10, 0x04, 0x12, 0x02};
    for (size_t i = 0; i < sizeof stages; ++i) {
        setup(false);
        CHECK(epd_init() == 0);
        mock.now = UINT32_MAX - 500; /* tick wraps while waiting */
        mock.after_command[stages[i]] = UINT32_MAX;
        CHECK(epd_display_frame(frame) == -ETIMEDOUT);
        const struct command *last = &mock.log[1 + i];
        CHECK(last->opcode == stages[i]);
        uint32_t limit = stages[i] == 0x12 ? EPD_REFRESH_TIMEOUT_MS + 10 : EPD_READY_TIMEOUT_MS;
        CHECK(mock.now - last->at == limit);
        check_recovery(2 + i);
    }

    setup(false);
    CHECK(epd_init() == 0);
    mock.frozen_clock = true;
    start = mock.now;
    hold_busy(&mock, UINT32_MAX);
    CHECK(epd_sleep() == -ETIMEDOUT);
    CHECK(mock.now - start == EPD_READY_TIMEOUT_MS);
    check_recovery(1);
}

static void test_deadline(void)
{
    setup(false);
    CHECK(epd_init() == 0);
    mock.now = UINT32_MAX - 25;
    hold_busy(&mock, EPD_READY_TIMEOUT_MS);
    CHECK(epd_sleep() == 0);
    expect(1, 0x07, 0xa5);
    CHECK(mock.log[1].at - mock.busy_at >= EPD_READY_TIMEOUT_MS);

    setup(false);
    CHECK(epd_init() == 0);
    mock.assert_delay = 5;
    hold_busy(&mock, 35);
    CHECK(!epd_is_busy()); /* BUSY only appears during the settling delay */
    CHECK(epd_sleep() == 0);
    CHECK(mock.log[1].at - mock.busy_at >= 40);

    setup(false);
    CHECK(epd_init() == 0);
    mock.scheduler_lag = 3; /* a late wake-up misses the deadline */
    hold_busy(&mock, EPD_READY_TIMEOUT_MS);
    CHECK(epd_sleep() == -ETIMEDOUT && mock.commands == 1);
    CHECK(mock.now - mock.busy_at == EPD_READY_TIMEOUT_MS + 3);
}

static void test_invalid_frame(void)
{
    setup(false);
    CHECK(epd_init() == 0);
    CHECK(epd_display_frame(NULL) == -EINVAL);
    const size_t end = sizeof frame - 1;
    uint8_t saved = frame[end];
    frame[end] = 0x40;
    CHECK(epd_display_frame(frame) == -EINVAL);
    frame[end] = 0x0f;
    CHECK(epd_display_frame(frame) == -EINVAL);
    CHECK(mock.commands == 1 && mock.used == 1);
    frame[end] = saved;
    CHECK(epd_display_frame(frame) == 0); /* invalid input requires no reset */
    mock.commands = 0;
    mock.used = 0;
    CHECK(epd_display_frame(frame) == 0 && mock.log[0].opcode == 0x10);
    CHECK(mock.resets == 1); /* power-off after a refresh still allows writes */
}

static void test_bus_errors(void)
{
    setup(false);
    mock.reset_error = -EIO;
    CHECK(epd_init() == -EIO && mock.commands == 0);
    mock.reset_error = 0;
    CHECK(epd_init() == 0);
    mock.read_error = -ENXIO;
    CHECK(epd_is_busy());
    CHECK(epd_display_frame(frame) == -ENXIO && mock.commands == 1);
    CHECK(epd_sleep() == -EPIPE);
    mock.read_error = 2; /* invalid raw GPIO level */
    CHECK(epd_init() == -EIO && mock.commands == 1);

    /* Fail each of the six command and five data writes in turn. */
    for (unsigned failure = 1; failure <= 11; ++failure) {
        setup(false);
        mock.fail_write = failure;
        int rc = epd_init();
        if (!rc) rc = epd_display_frame(frame);
        if (!rc) rc = epd_sleep();
        CHECK(rc == -EIO && mock.writes == failure);
        CHECK(epd_display_frame(frame) == -EPIPE && epd_sleep() == -EPIPE);
        CHECK(epd_init() == 0);
    }
}

static int nested_write(void *ctx, bool data, const uint8_t *bytes, size_t len)
{
    CHECK(epd_is_busy());
    CHECK(epd_bind_bus(&bus) == -EBUSY);
    CHECK(epd_init() == -EBUSY);
    CHECK(epd_display_frame(frame) == -EBUSY);
    CHECK(epd_sleep() == -EBUSY);
    return spi_write(ctx, data, bytes, len);
}

static void test_reentry(void)
{
    setup(false);
    struct epd_bus nested = bus;
    nested.write = nested_write;
    CHECK(epd_bind_bus(&nested) == 0);
    CHECK(epd_init() == 0 && epd_display_frame(frame) == 0 && epd_sleep() == 0);
    CHECK(mock.commands == 6);
}

int main(void)
{
    static const uint8_t palette[] = {0, 1, 2, 3, 5, 6};
    for (size_t i = 0; i < sizeof frame; ++i)
        frame[i] = (uint8_t)((palette[(i / 120) % 6] << 4) | palette[i % 6]);
    test_init_and_sleep();
    test_display(false);
    test_display(true);
    test_timeouts();
    test_deadline();
    test_invalid_frame();
    test_bus_errors();
    test_reentry();
    puts("Spectra 6: SPI order, 28,800 bytes, BUSY, timeouts, bus errors and recovery OK");
    return 0;
}
