#include "storage_service.h"

#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>

#include "sd_card_spi_espidf.h"

esp_err_t rh_storage_mount_and_scan(const rh_sd_config_t *config,
                                    rh_launcher_state_t *launcher,
                                    size_t *rom_count)
{
    if (!config || !launcher) return ESP_ERR_INVALID_ARG;
    if (rom_count) *rom_count = 0;

    esp_err_t err = rh_sd_card_mount(config);
    if (err != ESP_OK) return err;

    char rom_directory[96];
    const int written = snprintf(rom_directory, sizeof(rom_directory),
                                 "%s/roms", config->mount_point);
    if (written < 0 || (size_t)written >= sizeof(rom_directory)) {
        (void)rh_sd_card_unmount();
        return ESP_ERR_INVALID_ARG;
    }

    if (mkdir(rom_directory, 0775) != 0 && errno != EEXIST) {
        (void)rh_sd_card_unmount();
        return ESP_FAIL;
    }

    struct stat info;
    if (stat(rom_directory, &info) != 0 || !S_ISDIR(info.st_mode)) {
        (void)rh_sd_card_unmount();
        return ESP_FAIL;
    }

    const size_t found = rh_launcher_scan_rom_directory(launcher, rom_directory);
    if (rom_count) *rom_count = found;
    return ESP_OK;
}
