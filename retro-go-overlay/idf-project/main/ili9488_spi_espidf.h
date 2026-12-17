#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "driver/spi_master.h"
#include "esp_err.h"
#include "ili9488_spi.h"

/* Board-specific pins are supplied only after the physical wiring is verified. */
typedef struct {
    spi_host_device_t host;
    int mosi_gpio;
    int miso_gpio; /* -1 when the display does not return data */
    int sclk_gpio;
    int cs_gpio;
    int dc_gpio;
    int reset_gpio; /* -1 when reset is tied to the board reset */
    int clock_hz;
    size_t max_transfer_bytes; /* includes the 3-byte RGB666 pixel expansion */
    bool bus_already_initialized; /* share an existing SPI bus with SD/touch */
} rh_ili9488_spi_config_t;

typedef struct {
    rh_ili9488_spi_config_t config;
    spi_device_handle_t device;
    uint8_t *pixel_buffer;
    uint8_t *pixel_buffer_alt;
    size_t pixel_buffer_bytes;
    spi_transaction_t pixel_transactions[2];
    bool pixel_transaction_pending[2];
    bool bus_initialized; /* true only when this adapter owns the bus */
    bool device_initialized;
} rh_ili9488_spi_adapter_t;

esp_err_t rh_ili9488_spi_adapter_init(rh_ili9488_spi_adapter_t *adapter,
                                      const rh_ili9488_spi_config_t *config);
void rh_ili9488_spi_adapter_deinit(rh_ili9488_spi_adapter_t *adapter);
/* Wait for all queued pixel DMA transfers to complete. */
esp_err_t rh_ili9488_spi_sync(rh_ili9488_spi_adapter_t *adapter);

int rh_ili9488_spi_write_command(void *context, uint8_t command,
                                 const uint8_t *data, size_t length);
int rh_ili9488_spi_delay_ms(void *context, uint32_t milliseconds);
int rh_ili9488_spi_write_pixels(void *context, const uint16_t *pixels, size_t count);
rh_ili9488_transport_t rh_ili9488_spi_transport(rh_ili9488_spi_adapter_t *adapter);
