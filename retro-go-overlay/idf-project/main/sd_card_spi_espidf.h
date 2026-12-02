#pragma once

#include "esp_err.h"
#include "sd_card_config.h"

/*
 * Mount one SPI microSD module. The caller must provide verified GPIOs.
 * Set bus_already_initialized when sharing an SPI bus initialized elsewhere.
 */
esp_err_t rh_sd_card_mount(const rh_sd_config_t *config);
esp_err_t rh_sd_card_unmount(void);
