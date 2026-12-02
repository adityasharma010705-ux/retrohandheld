#pragma once
#include "xpt2046_spi.h"
#include "driver/spi_master.h"
#include "esp_err.h"

typedef struct {
    spi_device_handle_t device;
} rh_xpt2046_espidf_t;

/* Attach to an already initialized SPI bus. CS must be a confirmed GPIO. */
int rh_xpt2046_espidf_attach(rh_xpt2046_espidf_t *adapter, spi_host_device_t host,
                             int chip_select_gpio, int clock_hz);
esp_err_t rh_xpt2046_espidf_detach(rh_xpt2046_espidf_t *adapter);
rh_xpt2046_transport_t rh_xpt2046_espidf_transport(rh_xpt2046_espidf_t *adapter);
