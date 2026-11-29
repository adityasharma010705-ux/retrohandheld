#include "rom_catalog.h"

#include <ctype.h>
#include <string.h>

static int ends_with_ci(const char *value, const char *suffix)
{
    if (!value || !suffix) return 0;
    const size_t value_len = strlen(value);
    const size_t suffix_len = strlen(suffix);
    if (suffix_len > value_len) return 0;

    const char *tail = value + value_len - suffix_len;
    for (size_t i = 0; i < suffix_len; ++i) {
        if (tolower((unsigned char)tail[i]) !=
            tolower((unsigned char)suffix[i])) return 0;
    }
    return 1;
}

rh_rom_system_t rh_rom_classify_path(const char *path)
{
    if (!path || !*path) return RH_ROM_SYSTEM_UNKNOWN;
    if (ends_with_ci(path, ".gb")) return RH_ROM_SYSTEM_GB;
    if (ends_with_ci(path, ".gbc")) return RH_ROM_SYSTEM_GBC;
    if (ends_with_ci(path, ".nes")) return RH_ROM_SYSTEM_NES;
    if (ends_with_ci(path, ".sms")) return RH_ROM_SYSTEM_SMS;
    if (ends_with_ci(path, ".gg")) return RH_ROM_SYSTEM_GG;
    if (ends_with_ci(path, ".lnx")) return RH_ROM_SYSTEM_LYNX;
    if (ends_with_ci(path, ".pce")) return RH_ROM_SYSTEM_PCE;
    return RH_ROM_SYSTEM_UNKNOWN;
}

const char *rh_rom_system_name(rh_rom_system_t system)
{
    switch (system) {
    case RH_ROM_SYSTEM_GB: return "Game Boy";
    case RH_ROM_SYSTEM_GBC: return "Game Boy Color";
    case RH_ROM_SYSTEM_NES: return "NES";
    case RH_ROM_SYSTEM_SMS: return "Master System";
    case RH_ROM_SYSTEM_GG: return "Game Gear";
    case RH_ROM_SYSTEM_LYNX: return "Atari Lynx";
    case RH_ROM_SYSTEM_PCE: return "PC Engine";
    default: return "Unknown";
    }
}

int rh_rom_is_supported_filename(const char *filename)
{
    if (!filename || !*filename) return 0;
    if (strchr(filename, '/') || strchr(filename, '\\')) return 0;
    if (filename[0] == '.') return 0;
    return rh_rom_classify_path(filename) != RH_ROM_SYSTEM_UNKNOWN;
}
