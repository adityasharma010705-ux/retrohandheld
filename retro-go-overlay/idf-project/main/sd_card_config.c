#include "sd_card_config.h"

#include <stddef.h>
#include <string.h>

int rh_sd_config_is_valid(const rh_sd_config_t *config)
{
    if (!config) return 0;
    if (config->sclk_io_num < 0 || config->mosi_io_num < 0 ||
        config->miso_io_num < 0 || config->cs_io_num < 0) return 0;
    if (config->sclk_io_num == config->mosi_io_num ||
        config->sclk_io_num == config->miso_io_num ||
        config->sclk_io_num == config->cs_io_num ||
        config->mosi_io_num == config->miso_io_num ||
        config->mosi_io_num == config->cs_io_num ||
        config->miso_io_num == config->cs_io_num) return 0;
    if (!config->mount_point || config->mount_point[0] != '/') return 0;
    if (config->mount_point[1] == '\0') return 0;
    if (config->max_files <= 0 || config->max_freq_khz == 0 ||
        config->allocation_unit_size == 0) return 0;
    return 1;
}
