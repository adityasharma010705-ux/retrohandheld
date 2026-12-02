#pragma once

#include <stddef.h>
#include "esp_err.h"
#include "launcher.h"
#include "sd_card_config.h"

/* Mount the configured microSD card, ensure its ROM directory exists, and scan it. */
esp_err_t rh_storage_mount_and_scan(const rh_sd_config_t *config,
                                    rh_launcher_state_t *launcher,
                                    size_t *rom_count);
