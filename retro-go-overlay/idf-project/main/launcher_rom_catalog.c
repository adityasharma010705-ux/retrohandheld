#include "launcher.h"

static rh_rom_entry_t s_rom_entries[RH_LAUNCHER_MAX_ROMS];

size_t rh_launcher_scan_rom_directory(rh_launcher_state_t *state,
                                      const char *directory)
{
    if (!state) return 0;
    const size_t count = rh_rom_catalog_scan(directory, s_rom_entries,
                                             RH_LAUNCHER_MAX_ROMS);
    rh_launcher_set_roms(state, s_rom_entries, count);
    return count;
}
