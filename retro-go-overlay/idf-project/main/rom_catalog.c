#include "rom_catalog.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define RH_ROM_SCAN_MAX_DEPTH 4
#define RH_ROM_SCAN_PATH_MAX 256

static int equals_ci_n(const char *value, const char *expected, size_t length)
{
    for (size_t i = 0; i < length; ++i) {
        if (tolower((unsigned char)value[i]) !=
            tolower((unsigned char)expected[i])) return 0;
    }
    return 1;
}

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

static rh_rom_system_t system_from_folder(const char *folder, size_t length)
{
    if (length == 2 && equals_ci_n(folder, "gb", 2)) return RH_ROM_SYSTEM_GB;
    if (length == 3 && equals_ci_n(folder, "gbc", 3)) return RH_ROM_SYSTEM_GBC;
    if (length == 3 && equals_ci_n(folder, "nes", 3)) return RH_ROM_SYSTEM_NES;
    if (length == 3 && equals_ci_n(folder, "sms", 3)) return RH_ROM_SYSTEM_SMS;
    if (length == 2 && equals_ci_n(folder, "gg", 2)) return RH_ROM_SYSTEM_GG;
    if (length == 3 && equals_ci_n(folder, "pce", 3)) return RH_ROM_SYSTEM_PCE;
    if (length == 2 && equals_ci_n(folder, "gw", 2)) return RH_ROM_SYSTEM_GW;
    if (length == 3 && equals_ci_n(folder, "col", 3)) return RH_ROM_SYSTEM_COLECO;
    if (length == 3 && equals_ci_n(folder, "lnx", 3)) return RH_ROM_SYSTEM_LYNX;
    if (length == 4 && equals_ci_n(folder, "snes", 4)) return RH_ROM_SYSTEM_SNES;
    if (length == 3 && equals_ci_n(folder, "gba", 3)) return RH_ROM_SYSTEM_GBA;
    if (length == 3 && equals_ci_n(folder, "ngp", 3)) return RH_ROM_SYSTEM_NGP;
    if (length == 2 && equals_ci_n(folder, "ws", 2)) return RH_ROM_SYSTEM_WONDERSWAN;
    if (length == 2 && equals_ci_n(folder, "md", 2)) return RH_ROM_SYSTEM_GENESIS;
    if (length == 3 && equals_ci_n(folder, "msx", 3)) return RH_ROM_SYSTEM_MSX;
    return RH_ROM_SYSTEM_UNKNOWN;
}

rh_rom_system_t rh_rom_classify_path(const char *path)
{
    if (!path || !*path) return RH_ROM_SYSTEM_UNKNOWN;

    const int is_archive = ends_with_ci(path, ".zip") || ends_with_ci(path, ".rom");
    if (is_archive) {
        /* Search every directory component, not only the immediate parent.
         * This supports layouts such as /roms/nes/homebrew/game.zip. */
        const char *segment = path;
        for (const char *p = path; ; ++p) {
            if (*p == '/' || *p == 0) {
                if (*p == '/') {
                    const rh_rom_system_t system =
                        system_from_folder(segment, (size_t)(p - segment));
                    if (system != RH_ROM_SYSTEM_UNKNOWN) return system;
                    segment = p + 1;
                } else {
                    break;
                }
            }
        }
        return RH_ROM_SYSTEM_UNKNOWN;
    }

    if (ends_with_ci(path, ".gb")) return RH_ROM_SYSTEM_GB;
    if (ends_with_ci(path, ".sfc") || ends_with_ci(path, ".smc")) return RH_ROM_SYSTEM_SNES;
    if (ends_with_ci(path, ".gba")) return RH_ROM_SYSTEM_GBA;
    if (ends_with_ci(path, ".ngp") || ends_with_ci(path, ".ngc")) return RH_ROM_SYSTEM_NGP;
    if (ends_with_ci(path, ".ws") || ends_with_ci(path, ".wsc")) return RH_ROM_SYSTEM_WONDERSWAN;
    if (ends_with_ci(path, ".md") || ends_with_ci(path, ".gen") || ends_with_ci(path, ".bin")) return RH_ROM_SYSTEM_GENESIS;
    if (ends_with_ci(path, ".mx1") || ends_with_ci(path, ".mx2") || ends_with_ci(path, ".dsk")) return RH_ROM_SYSTEM_MSX;
    if (ends_with_ci(path, ".gbc")) return RH_ROM_SYSTEM_GBC;
    if (ends_with_ci(path, ".nes") || ends_with_ci(path, ".fc") ||
        ends_with_ci(path, ".fds") || ends_with_ci(path, ".nsf")) return RH_ROM_SYSTEM_NES;
    if (ends_with_ci(path, ".sms") || ends_with_ci(path, ".sg")) return RH_ROM_SYSTEM_SMS;
    if (ends_with_ci(path, ".gg")) return RH_ROM_SYSTEM_GG;
    if (ends_with_ci(path, ".lnx")) return RH_ROM_SYSTEM_LYNX;
    if (ends_with_ci(path, ".pce")) return RH_ROM_SYSTEM_PCE;
    if (ends_with_ci(path, ".gw")) return RH_ROM_SYSTEM_GW;
    if (ends_with_ci(path, ".col")) return RH_ROM_SYSTEM_COLECO;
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
    case RH_ROM_SYSTEM_GW: return "Game & Watch";
    case RH_ROM_SYSTEM_COLECO: return "ColecoVision";
    case RH_ROM_SYSTEM_SNES: return "Super Nintendo";
    case RH_ROM_SYSTEM_GBA: return "Game Boy Advance";
    case RH_ROM_SYSTEM_NGP: return "Neo Geo Pocket";
    case RH_ROM_SYSTEM_WONDERSWAN: return "WonderSwan";
    case RH_ROM_SYSTEM_GENESIS: return "Sega Mega Drive";
    case RH_ROM_SYSTEM_MSX: return "MSX";
    default: return "Unknown";
    }
}

const char *rh_rom_system_app_name(rh_rom_system_t system)
{
    switch (system) {
    case RH_ROM_SYSTEM_GB: return "gb";
    case RH_ROM_SYSTEM_GBC: return "gbc";
    case RH_ROM_SYSTEM_NES: return "nes";
    case RH_ROM_SYSTEM_SMS: return "sms";
    case RH_ROM_SYSTEM_GG: return "gg";
    case RH_ROM_SYSTEM_LYNX: return "lnx";
    case RH_ROM_SYSTEM_PCE: return "pce";
    case RH_ROM_SYSTEM_GW: return "gw";
    case RH_ROM_SYSTEM_COLECO: return "col";
    case RH_ROM_SYSTEM_SNES: return "snes";
    case RH_ROM_SYSTEM_GBA: return "gba";
    case RH_ROM_SYSTEM_NGP: return "ngp";
    case RH_ROM_SYSTEM_WONDERSWAN: return "ws";
    case RH_ROM_SYSTEM_GENESIS: return "md";
    case RH_ROM_SYSTEM_MSX: return "msx";
    default: return NULL;
    }
}

int rh_rom_is_supported_filename(const char *filename)
{
    if (!filename || !*filename) return 0;
    if (strchr(filename, '/') || strchr(filename, '\\')) return 0;
    if (filename[0] == '.') return 0;
    return rh_rom_classify_path(filename) != RH_ROM_SYSTEM_UNKNOWN ||
           ends_with_ci(filename, ".zip") || ends_with_ci(filename, ".rom");
}

static void scan_directory(const char *root, const char *relative,
                           unsigned depth, rh_rom_entry_t *entries,
                           size_t capacity, size_t *count)
{
    if (depth > RH_ROM_SCAN_MAX_DEPTH || *count >= capacity) return;

    char directory[RH_ROM_SCAN_PATH_MAX];
    int written = relative[0]
        ? snprintf(directory, sizeof(directory), "%s/%s", root, relative)
        : snprintf(directory, sizeof(directory), "%s", root);
    if (written < 0 || (size_t)written >= sizeof(directory)) return;

    DIR *dir = opendir(directory);
    if (!dir) return;

    struct dirent *item;
    while (*count < capacity && (item = readdir(dir)) != NULL) {
        if (item->d_name[0] == '.') continue;

        char child_relative[RH_ROM_NAME_MAX];
        written = relative[0]
            ? snprintf(child_relative, sizeof(child_relative), "%s/%s",
                       relative, item->d_name)
            : snprintf(child_relative, sizeof(child_relative), "%s", item->d_name);
        if (written < 0 || (size_t)written >= sizeof(child_relative)) continue;

        char child_path[RH_ROM_SCAN_PATH_MAX];
        written = snprintf(child_path, sizeof(child_path), "%s/%s",
                           root, child_relative);
        if (written < 0 || (size_t)written >= sizeof(child_path)) continue;

        struct stat info;
        if (stat(child_path, &info) != 0) continue;

        if (S_ISDIR(info.st_mode)) {
            scan_directory(root, child_relative, depth + 1,
                           entries, capacity, count);
        } else if (S_ISREG(info.st_mode) &&
                   rh_rom_is_supported_filename(item->d_name) &&
                   rh_rom_classify_path(child_relative) != RH_ROM_SYSTEM_UNKNOWN) {
            const size_t len = strlen(child_relative);
            memcpy(entries[*count].filename, child_relative, len + 1);
            entries[*count].system = rh_rom_classify_path(child_relative);
            ++(*count);
        }
    }

    closedir(dir);
}

size_t rh_rom_catalog_scan(const char *directory,
                           rh_rom_entry_t *entries,
                           size_t capacity)
{
    if (!directory || !entries || capacity == 0) return 0;
    size_t count = 0;
    scan_directory(directory, "", 0, entries, capacity, &count);
    return count;
}

int rh_rom_build_full_path(const char *rom_root,
                           const rh_rom_entry_t *entry,
                           char *out,
                           size_t out_size)
{
    if (!rom_root || rom_root[0] != '/' || !entry || !out || out_size == 0)
        return -1;
    if (!entry->filename[0] || entry->filename[0] == '/' ||
        strchr(entry->filename, 92) ||
        rh_rom_classify_path(entry->filename) != entry->system ||
        entry->system == RH_ROM_SYSTEM_UNKNOWN)
        return -1;

    const char *segment = entry->filename;
    for (const char *p = entry->filename; ; ++p) {
        if (*p == '/' || *p == 0) {
            const size_t length = (size_t)(p - segment);
            if (length == 0 || (length == 1 && segment[0] == '.') ||
                (length == 2 && segment[0] == '.' && segment[1] == '.'))
                return -1;
            if (*p == 0) break;
            segment = p + 1;
        } else if ((unsigned char)*p < 32) {
            return -1;
        }
    }

    const size_t root_len = strlen(rom_root);
    const char *separator = root_len > 0 && rom_root[root_len - 1] == '/' ? "" : "/";
    const int written = snprintf(out, out_size, "%s%s%s",
                                 rom_root, separator, entry->filename);
    if (written < 0 || (size_t)written >= out_size) {
        out[0] = 0;
        return -1;
    }
    return 0;
}
