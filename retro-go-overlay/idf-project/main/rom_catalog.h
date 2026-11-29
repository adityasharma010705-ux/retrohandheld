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
    RH_ROM_SYSTEM_PCE
} rh_rom_system_t;

/* Classify a ROM by its final filename extension, case-insensitively. */
rh_rom_system_t rh_rom_classify_path(const char *path);
const char *rh_rom_system_name(rh_rom_system_t system);
/* Accept only a non-empty leaf filename with a supported ROM extension. */
int rh_rom_is_supported_filename(const char *filename);
