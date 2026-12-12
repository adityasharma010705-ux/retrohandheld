#include "storage_service.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#if defined(RETRO_GO)
#include "rg_system.h"
#else
#include "sd_card_spi_espidf.h"
#endif

static esp_err_t ensure_directory(const char *path)
{
#if defined(RETRO_GO)
    if (!rg_storage_mkdir(path)) return ESP_FAIL;
    return rg_storage_stat(path).is_dir ? ESP_OK : ESP_FAIL;
#else
    if (mkdir(path, 0775) != 0 && errno != EEXIST) return ESP_FAIL;

    struct stat info;
    if (stat(path, &info) != 0 || !S_ISDIR(info.st_mode)) return ESP_FAIL;
    return ESP_OK;
#endif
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

#if defined(RETRO_GO)
    /*
     * Retro-Go owns the SD/SPI mount in this build. Calling the local
     * rh_sd_card_mount() as well would initialize/mount the same card twice.
     * rg_storage_init() also applies Retro-Go's probing-speed retry logic.
     */
    if (!config->mount_point || config->mount_point[0] != '/' ||
        strcmp(config->mount_point, RG_STORAGE_ROOT) != 0)
        return ESP_ERR_INVALID_ARG;
    if (!rg_storage_ready()) rg_storage_init();
    if (!rg_storage_ready()) return ESP_FAIL;
#else
    esp_err_t err = rh_sd_card_mount(config);
    if (err != ESP_OK) return err;
#endif

    /*
     * Keep the card layout predictable. Never format the card here:
     * missing directories are created and existing user files are untouched.
     */
    static const char *const directories[] = {
        "roms", "saves", "savestates", "screenshots", "system",
        "retro-go", "retro-go/bios", "retro-go/cache",
        "retro-go/config", "retro-go/saves"
    };
    char path[160];

    for (size_t i = 0; i < sizeof(directories) / sizeof(directories[0]); ++i) {
        const int written = snprintf(path, sizeof(path), "%s/%s",
                                     config->mount_point, directories[i]);
        if (written < 0 || (size_t)written >= sizeof(path)) return ESP_ERR_INVALID_ARG;
        esp_err_t err = ensure_directory(path);
        if (err != ESP_OK) return err;
    }

    const int written = snprintf(path, sizeof(path), "%s/roms",
                                 config->mount_point);
    if (written < 0 || (size_t)written >= sizeof(path)) return ESP_ERR_INVALID_ARG;

    const size_t found = rh_launcher_scan_rom_directory(launcher, path);
    if (rom_count) *rom_count = found;
    return ESP_OK;
}

/*
 * Eject is an explicit, launcher-idle operation. Do not call while an
 * emulator, save-state writer, or file browser has files open on the card.
 * There is no card-detect switch wired in the current candidate pin map.
 */
esp_err_t rh_storage_eject(rh_launcher_state_t *launcher)
{
    if (!launcher) return ESP_ERR_INVALID_ARG;

    /* Invalidate the in-memory catalog before the filesystem disappears. */
    rh_launcher_set_roms(launcher, NULL, 0);

#if defined(RETRO_GO)
    if (!rg_storage_ready()) return ESP_ERR_INVALID_STATE;
    rg_storage_commit();
    rg_storage_deinit();
    return rg_storage_ready() ? ESP_FAIL : ESP_OK;
#else
    return rh_sd_card_unmount();
#endif
}

esp_err_t rh_storage_remount_and_scan(const rh_sd_config_t *config,
                                      rh_launcher_state_t *launcher,
                                      size_t *rom_count)
{
    if (!config || !launcher) return ESP_ERR_INVALID_ARG;

#if defined(RETRO_GO)
    if (rg_storage_ready()) return ESP_ERR_INVALID_STATE;
#else
    /* The local SDSPI adapter rejects a second mount until the first is gone. */
#endif

    return rh_storage_mount_and_scan(config, launcher, rom_count);
}
