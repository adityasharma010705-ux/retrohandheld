#include "rom_catalog.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(rh_rom_classify_path("/ROMS/gb/Mario.gb") == RH_ROM_SYSTEM_GB);
    assert(rh_rom_classify_path("ZELDA.GBC") == RH_ROM_SYSTEM_GBC);
    assert(rh_rom_classify_path("contra.nes") == RH_ROM_SYSTEM_NES);
    assert(rh_rom_classify_path("sonic.sms") == RH_ROM_SYSTEM_SMS);
    assert(rh_rom_classify_path("sonic.gg") == RH_ROM_SYSTEM_GG);
    assert(rh_rom_classify_path("game.lnx") == RH_ROM_SYSTEM_LYNX);
    assert(rh_rom_classify_path("game.pce") == RH_ROM_SYSTEM_PCE);
    assert(rh_rom_classify_path("game.zip") == RH_ROM_SYSTEM_UNKNOWN);
    assert(rh_rom_classify_path(NULL) == RH_ROM_SYSTEM_UNKNOWN);
    assert(rh_rom_is_supported_filename("Mario.gb"));
    assert(rh_rom_is_supported_filename("ZELDA.GBC"));
    assert(!rh_rom_is_supported_filename(".hidden.gb"));
    assert(!rh_rom_is_supported_filename("folder/Mario.gb"));
    assert(!rh_rom_is_supported_filename("../Mario.gb"));
    assert(!rh_rom_is_supported_filename("readme.txt"));
    assert(!rh_rom_is_supported_filename(NULL));
    assert(rh_rom_system_name(RH_ROM_SYSTEM_NES)[0] == 'N');
    puts("ROM catalog tests passed");
    return 0;
}
