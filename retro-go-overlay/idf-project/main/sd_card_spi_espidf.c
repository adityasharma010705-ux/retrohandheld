#include "sd_card_spi_espidf.h"
#include "config.h"

#include <string.h>

#include "driver/spi_common.h"
#include "driver/spi_master.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdspi_host.h"

static sdmmc_card_t *s_card;
static char s_mount_point[32];
static int s_owns_bus;
static spi_host_device_t s_host_id = RG_STORAGE_SDSPI_HOST;

esp_err_t rh_sd_card_mount(const rh_sd_config_t *config)
{
    if (!rh_sd_config_is_valid(config)) return ESP_ERR_INVALID_ARG;
    if (s_card) return ESP_ERR_INVALID_STATE;
    if (strlen(config->mount_point) >= sizeof(s_mount_point)) {
        return ESP_ERR_INVALID_ARG;
    }

    const spi_host_device_t host_id = RG_STORAGE_SDSPI_HOST;
    s_host_id = host_id;
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = host_id;
    host.max_freq_khz = config->max_freq_khz;

    if (!config->bus_already_initialized) {
        spi_bus_config_t bus_cfg = {
            .mosi_io_num = config->mosi_io_num,
            .miso_io_num = config->miso_io_num,
            .sclk_io_num = config->sclk_io_num,
            .quadwp_io_num = -1,
            .quadhd_io_num = -1,
            .max_transfer_sz = 0,
        };
        esp_err_t err = spi_bus_initialize(host_id, &bus_cfg, SDSPI_DEFAULT_DMA);
        if (err != ESP_OK) return err;
        s_owns_bus = 1;
    } else {
        s_owns_bus = 0;
    }

    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.host_id = host_id;
    slot_config.gpio_cs = config->cs_io_num;

    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = config->format_if_mount_failed != 0,
        .max_files = config->max_files,
        .allocation_unit_size = config->allocation_unit_size,
    };

    esp_err_t err = esp_vfs_fat_sdspi_mount(config->mount_point, &host,
                                             &slot_config, &mount_config,
                                             &s_card);
    if (err != ESP_OK) {
        if (s_owns_bus) {
            spi_bus_free(host_id);
            s_owns_bus = 0;
        }
        s_card = NULL;
        return err;
    }

    memcpy(s_mount_point, config->mount_point, strlen(config->mount_point) + 1);
    return ESP_OK;
}

esp_err_t rh_sd_card_unmount(void)
{
    if (!s_card) return ESP_ERR_INVALID_STATE;

    esp_err_t err = esp_vfs_fat_sdcard_unmount(s_mount_point, s_card);
    if (err != ESP_OK) return err;

    s_card = NULL;
    s_mount_point[0] = '\0';
    if (s_owns_bus) {
        err = spi_bus_free(s_host_id);
        if (err != ESP_OK) return err;
        s_owns_bus = 0;
    }
    return ESP_OK;
}
