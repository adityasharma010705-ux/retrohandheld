#pragma once

#include <stddef.h>

typedef enum {
    RH_ROM_SYSTEM_UNKNOWN = 0,
    RH_ROM_SYSTEM_GB,
    RH_ROM_SYSTEM_GBC,
    RH_ROM_SYSTEM_NES,
    RH_ROM_SYSTEM_SMS,
    RH_ROM_SYSTEM_GG,
    RH_ROM_SYSTEM_LYNX,
    RH_ROM_SYSTEM_PCE,
    RH_ROM_SYSTEM_GW,
    RH_ROM_SYSTEM_COLECO,
    RH_ROM_SYSTEM_SNES,
    RH_ROM_SYSTEM_GBA,
    RH_ROM_SYSTEM_NGP,
    RH_ROM_SYSTEM_WONDERSWAN,
    RH_ROM_SYSTEM_GENESIS,
    RH_ROM_SYSTEM_MSX
} rh_rom_system_t;

#define RH_ROM_NAME_MAX 128

typedef struct {
    char filename[RH_ROM_NAME_MAX];
    rh_rom_system_t system;
} rh_rom_entry_t;

/* Classify a ROM by its final filename extension, case-insensitively. */
rh_rom_system_t rh_rom_classify_path(const char *path);
const char *rh_rom_system_name(rh_rom_system_t system);
/* Retro-Go application/config namespace for the matching emulator core. */
const char *rh_rom_system_app_name(rh_rom_system_t system);
/* Accept only a non-empty leaf filename with a supported ROM extension. */
int rh_rom_is_supported_filename(const char *filename);
/*
 * Scan one already-mounted ROM directory. Returns entries written, capped at
 * capacity. A zero capacity is valid. Filesystem mounting is intentionally
 * handled by the platform adapter, not this portable catalog module.
 */
size_t rh_rom_catalog_scan(const char *directory,
                           rh_rom_entry_t *entries,
                           size_t capacity);
/* Safely join a catalog-relative ROM filename to an absolute ROM root. */
int rh_rom_build_full_path(const char *rom_root,
                           const rh_rom_entry_t *entry,
                           char *out,
                           size_t out_size);
