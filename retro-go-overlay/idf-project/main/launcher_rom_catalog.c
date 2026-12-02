#include "launcher.h"

size_t rh_launcher_scan_rom_directory(rh_launcher_state_t *state,
                                      const char *directory)
{
    if (!state) return 0;
    const size_t count = rh_rom_catalog_scan(directory, state->roms,
                                             RH_LAUNCHER_MAX_ROMS);
    state->rom_count = count;
    if (state->selected_rom >= count) {
        state->selected_rom = count ? count - 1 : 0;
    }
    return count;
}
