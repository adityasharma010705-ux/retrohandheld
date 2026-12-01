#pragma once

#include "ili9488_spi.h"
#include "driver/spi_master.h"
#include "esp_err.h"

typedef struct {
    spi_host_device_t host;
    int mosi_gpio;
    int miso_gpio; /* -1 when not connected */
    int sclk_gpio;
    int cs_gpio;
    int dc_gpio;
    int reset_gpio; /* -1 when not connected */
    int clock_hz;
    size_t max_transfer_bytes;
} rh_ili9488_spi_config_t;

typedef struct {
    rh_ili9488_spi_config_t config;
    spi_device_handle_t device;
    uint8_t *pixel_buffer;
    size_t pixel_buffer_bytes;
    bool bus_initialized;
    bool device_initialized;
} rh_ili9488_spi_adapter_t;

/* GPIO values must be verified by the user; this adapter is not initialized by app_main. */
esp_err_t rh_ili9488_spi_adapter_init(rh_ili9488_spi_adapter_t *adapter,
                                      const rh_ili9488_spi_config_t *config);
void rh_ili9488_spi_adapter_deinit(rh_ili9488_spi_adapter_t *adapter);
rh_ili9488_transport_t rh_ili9488_spi_transport(rh_ili9488_spi_adapter_t *adapter);
int rh_ili9488_spi_write_command(void *context, uint8_t command, const uint8_t *data, size_t length);
int rh_ili9488_spi_delay_ms(void *context, uint32_t milliseconds);
int rh_ili9488_spi_write_pixels(void *context, const uint16_t *pixels, size_t count);
