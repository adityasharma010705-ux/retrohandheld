#include "storage_service.h"

#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>

#include "sd_card_spi_espidf.h"

static esp_err_t ensure_directory(const char *path)
{
    if (mkdir(path, 0775) != 0 && errno != EEXIST) return ESP_FAIL;

    struct stat info;
    if (stat(path, &info) != 0 || !S_ISDIR(info.st_mode)) return ESP_FAIL;
    return ESP_OK;
}

static esp_err_t make_card_directory(const char *mount_point,
                                     const char *name,
                                     char *path,
                                     size_t path_size)
{
    const int written = snprintf(path, path_size, "%s/%s", mount_point, name);
    if (written < 0 || (size_t)written >= path_size) return ESP_ERR_INVALID_ARG;
    return ensure_directory(path);
}

esp_err_t rh_storage_mount_and_scan(const rh_sd_config_t *config,
                                    rh_launcher_state_t *launcher,
                                    size_t *rom_count)
{
    if (!config || !launcher) return ESP_ERR_INVALID_ARG;
    if (rom_count) *rom_count = 0;

    esp_err_t err = rh_sd_card_mount(config);
    if (err != ESP_OK) return err;

    /*
     * Keep the card layout predictable for the launcher and emulator
     * backends. Never format the card here: a missing directory is created,
     * while existing user files are left untouched.
     */
    static const char *const directories[] = {
        "roms", "saves", "savestates", "screenshots", "system"
    };
    char path[128];

    for (size_t i = 0; i < sizeof(directories) / sizeof(directories[0]); ++i) {
        err = make_card_directory(config->mount_point, directories[i],
                                  path, sizeof(path));
        if (err != ESP_OK) {
            (void)rh_sd_card_unmount();
            return err;
        }
    }

    err = make_card_directory(config->mount_point, "roms",
                              path, sizeof(path));
    if (err != ESP_OK) {
        (void)rh_sd_card_unmount();
        return err;
    }

    const size_t found = rh_launcher_scan_rom_directory(launcher, path);
    if (rom_count) *rom_count = found;
    return ESP_OK;
}
