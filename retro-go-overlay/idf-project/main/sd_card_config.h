#pragma once

#include <stdint.h>

typedef struct {
    int sclk_io_num;
    int mosi_io_num;
    int miso_io_num;
    int cs_io_num;
    const char *mount_point;
    int max_files;
    uint32_t max_freq_khz;
    uint32_t allocation_unit_size;
    int format_if_mount_failed;
    int bus_already_initialized;
} rh_sd_config_t;

/* Hardware-neutral validation; no GPIO defaults are supplied. */
int rh_sd_config_is_valid(const rh_sd_config_t *config);
