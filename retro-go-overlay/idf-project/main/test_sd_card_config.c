#include "sd_card_config.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    rh_sd_config_t config = {
        .sclk_io_num = 12,
        .mosi_io_num = 11,
        .miso_io_num = 13,
        .cs_io_num = 10,
        .mount_point = "/sdcard",
        .max_files = 5,
        .max_freq_khz = 20000,
        .allocation_unit_size = 16 * 1024,
        .format_if_mount_failed = 0,
        .bus_already_initialized = 0,
    };

    assert(rh_sd_config_is_valid(&config));
    config.cs_io_num = config.sclk_io_num;
    assert(!rh_sd_config_is_valid(&config));
    config.cs_io_num = 10;
    config.mount_point = "sdcard";
    assert(!rh_sd_config_is_valid(&config));
    config.mount_point = "/";
    assert(!rh_sd_config_is_valid(&config));
    config.mount_point = "/sdcard";
    config.max_files = 0;
    assert(!rh_sd_config_is_valid(&config));
    assert(!rh_sd_config_is_valid(NULL));

    puts("SD-card configuration tests passed");
    return 0;
}
