#pragma once

/* Host-only declarations for the Zephyr subset used by port.c. These
 * deliberately omit all fields and functions the adapter does not need. */
#if !defined(OST_FAKE_HAL) || defined(__ZEPHYR__)
#error "Do not link the fake HAL into device firmware"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

struct device { bool ready; };
typedef uint8_t gpio_pin_t;
typedef uint32_t gpio_flags_t;
enum { GPIO_INPUT = 1, GPIO_OUTPUT_LOW, GPIO_OUTPUT_HIGH };
struct gpio_dt_spec { const struct device *port; gpio_pin_t pin; };
struct spi_dt_spec { const struct device *bus; };
struct spi_buf { void *buf; size_t len; };
struct spi_buf_set { const struct spi_buf *buffers; size_t count; };

bool spi_is_ready_dt(const struct spi_dt_spec *spec);
int spi_write_dt(const struct spi_dt_spec *spec, const struct spi_buf_set *tx);
bool gpio_is_ready_dt(const struct gpio_dt_spec *spec);
int gpio_pin_configure_dt(const struct gpio_dt_spec *spec, gpio_flags_t flags);
int gpio_pin_set_raw(const struct device *port, gpio_pin_t pin, int value);
int gpio_pin_get_raw(const struct device *port, gpio_pin_t pin);
uint32_t k_uptime_get_32(void);
int32_t k_msleep(int32_t ms);
int sys_csrand_get(void *dst, size_t len);

struct flash_area {
    const struct device *fa_dev;
    off_t fa_off;
    size_t fa_size;
};
struct flash_pages_info { off_t start_offset; size_t size; };
int flash_area_open(uint8_t id, const struct flash_area **area);
void flash_area_close(const struct flash_area *area);
bool flash_area_device_is_ready(const struct flash_area *area);
uint32_t flash_area_align(const struct flash_area *area);
uint8_t flash_area_erased_val(const struct flash_area *area);
int flash_get_page_info_by_offs(const struct device *dev, off_t offset,
                                struct flash_pages_info *info);
int flash_area_read(const struct flash_area *area, off_t off, void *dst, size_t len);
int flash_area_write(const struct flash_area *area, off_t off, const void *src, size_t len);
int flash_area_erase(const struct flash_area *area, off_t off, size_t len);

/* Test controls and trace. No addresses or random bytes come from a board. */
struct fake_command {
    uint8_t opcode;
    size_t offset, len;
};

struct fake_hal {
    struct fake_command log[16];
    uint8_t bytes[28800 + 16];
    size_t commands, used;
    uint32_t now, busy_ms;
    unsigned resets, spi_calls, erases, writes;
    bool opened, stuck_busy, busy_active_high;
    int spi_error, gpio_error, random_error, flash_error;
    int next_read_error;
    uint8_t random_seed;
    uint32_t alignment;
    size_t page_size, area_size;
    size_t tear_after; /* simulate a partially programmed next write */
};

extern struct fake_hal fake;
extern const struct ost_nrf_config fake_config;
void fake_reset(void);
