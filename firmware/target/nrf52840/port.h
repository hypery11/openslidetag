#pragma once

#include "epd_spectra6.h"
#include "finder.h"
#include "flash_port.h"

struct spi_dt_spec;
struct gpio_dt_spec;
struct flash_area;

/* Board-owned Zephyr devicetree specs must outlive the port. SPI owns CS.
 * The GPIO callbacks use electrical levels, including the raw BUSY input. */
struct ost_nrf_config {
    const struct spi_dt_spec *spi;
    const struct gpio_dt_spec *dc, *reset, *busy;
    bool busy_active_high;
    uint8_t gallery_area_id;
};

struct ost_nrf_port {
    struct epd_bus panel;
    struct finder_port finder;
    struct ost_flash_port flash;
    struct ost_nrf_config config;
    const struct flash_area *area;
};

/* Zero-initialize first. Opening does not format or erase the partition.
 * The caller supplies finder.ctx, finder.publish and finder.buzzer before
 * starting the app. Stop the app and close the gallery before closing here. */
int ost_nrf_open(struct ost_nrf_port *port, const struct ost_nrf_config *config);
void ost_nrf_close(struct ost_nrf_port *port);
int ost_nrf_random(uint8_t *dst, size_t len);
