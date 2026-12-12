#pragma once

#include <stddef.h>
#include "esp_err.h"
#include "launcher.h"
#include "sd_card_config.h"

/* Mount the configured microSD card, ensure its ROM directory exists, and scan it. */
esp_err_t rh_storage_mount_and_scan(const rh_sd_config_t *config,
                                    rh_launcher_state_t *launcher,
                                    size_t *rom_count);

/*
 * Explicit eject/remount for an SD-card swap. Call only from the launcher
 * after closing every ROM/save/file handle; no card-detect GPIO is wired.
 */
esp_err_t rh_storage_eject(rh_launcher_state_t *launcher);
esp_err_t rh_storage_remount_and_scan(const rh_sd_config_t *config,
                                      rh_launcher_state_t *launcher,
                                      size_t *rom_count);
