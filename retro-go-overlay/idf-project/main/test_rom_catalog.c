#define _GNU_SOURCE
#include "rom_catalog.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void make_file(const char *dir, const char *name)
{
    char path[256];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    FILE *file = fopen(path, "w");
    assert(file != NULL);
    fputs("test", file);
    fclose(file);
}

int main(void)
{
    assert(rh_rom_classify_path("/ROMS/gb/Mario.gb") == RH_ROM_SYSTEM_GB);
    assert(rh_rom_classify_path("ZELDA.GBC") == RH_ROM_SYSTEM_GBC);
    assert(rh_rom_classify_path("contra.nes") == RH_ROM_SYSTEM_NES);
    assert(rh_rom_classify_path("contra.fc") == RH_ROM_SYSTEM_NES);
    assert(rh_rom_classify_path("disk.fds") == RH_ROM_SYSTEM_NES);
    assert(rh_rom_classify_path("music.nsf") == RH_ROM_SYSTEM_NES);
    assert(rh_rom_classify_path("game.sg") == RH_ROM_SYSTEM_SMS);
    assert(rh_rom_classify_path("watch.gw") == RH_ROM_SYSTEM_GW);
    assert(rh_rom_classify_path("game.col") == RH_ROM_SYSTEM_COLECO);
    assert(rh_rom_classify_path("sonic.sms") == RH_ROM_SYSTEM_SMS);
    assert(rh_rom_classify_path("sonic.gg") == RH_ROM_SYSTEM_GG);
    assert(rh_rom_classify_path("game.lnx") == RH_ROM_SYSTEM_LYNX);
    assert(rh_rom_classify_path("game.pce") == RH_ROM_SYSTEM_PCE);
    assert(rh_rom_classify_path("game.ngp") == RH_ROM_SYSTEM_NGP);
    assert(rh_rom_classify_path("game.ngc") == RH_ROM_SYSTEM_NGP);
    assert(rh_rom_classify_path("game.ws") == RH_ROM_SYSTEM_WONDERSWAN);
    assert(rh_rom_classify_path("game.wsc") == RH_ROM_SYSTEM_WONDERSWAN);
    assert(rh_rom_classify_path("game.md") == RH_ROM_SYSTEM_GENESIS);
    assert(rh_rom_classify_path("game.gen") == RH_ROM_SYSTEM_GENESIS);
    assert(rh_rom_classify_path("game.mx1") == RH_ROM_SYSTEM_MSX);
    assert(rh_rom_classify_path("game.mx2") == RH_ROM_SYSTEM_MSX);
    assert(rh_rom_classify_path("game.dsk") == RH_ROM_SYSTEM_MSX);
    assert(rh_rom_classify_path("/roms/gb/Pokemon.zip") == RH_ROM_SYSTEM_GB);
    assert(rh_rom_classify_path("/roms/GBC/Zelda.zip") == RH_ROM_SYSTEM_GBC);
    assert(rh_rom_classify_path("/roms/nes/Contra.zip") == RH_ROM_SYSTEM_NES);
    assert(rh_rom_classify_path("/roms/sms/Sonic.zip") == RH_ROM_SYSTEM_SMS);
    assert(rh_rom_classify_path("/roms/gg/Sonic.zip") == RH_ROM_SYSTEM_GG);
    assert(rh_rom_classify_path("/roms/pce/Bonk.zip") == RH_ROM_SYSTEM_PCE);
    assert(rh_rom_classify_path("/roms/gw/Watch.zip") == RH_ROM_SYSTEM_GW);
    assert(rh_rom_classify_path("/roms/gw/Watch.rom") == RH_ROM_SYSTEM_GW);
    assert(rh_rom_classify_path("/roms/nes/homebrew/Contra.zip") == RH_ROM_SYSTEM_NES);
    assert(rh_rom_classify_path("/roms/gb/favorites/Pokemon.rom") == RH_ROM_SYSTEM_GB);
    assert(rh_rom_classify_path("/roms/col/Box.rom") == RH_ROM_SYSTEM_COLECO);
    assert(rh_rom_classify_path("/roms/ngp/SNK.ngc.zip") == RH_ROM_SYSTEM_NGP);
    assert(rh_rom_classify_path("/roms/ws/ClockTower.wsc.zip") == RH_ROM_SYSTEM_WONDERSWAN);
    assert(rh_rom_classify_path("/roms/msx/MSX2.ROM") == RH_ROM_SYSTEM_MSX);
    assert(rh_rom_classify_path("/roms/md/Sonic.bin") == RH_ROM_SYSTEM_GENESIS);
    assert(rh_rom_classify_path("/roms/Pokemon.zip") == RH_ROM_SYSTEM_UNKNOWN);
    assert(rh_rom_classify_path("game.zip") == RH_ROM_SYSTEM_UNKNOWN);
    assert(rh_rom_classify_path(NULL) == RH_ROM_SYSTEM_UNKNOWN);
    assert(rh_rom_is_supported_filename("Mario.gb"));
    assert(rh_rom_is_supported_filename("ZELDA.GBC"));
    assert(rh_rom_is_supported_filename("Pokemon.zip"));
    assert(!rh_rom_is_supported_filename(".hidden.gb"));
    assert(!rh_rom_is_supported_filename("folder/Mario.gb"));
    assert(!rh_rom_is_supported_filename("folder\\Mario.gb"));
    assert(!rh_rom_is_supported_filename("../Mario.gb"));
    assert(!rh_rom_is_supported_filename("readme.txt"));
    assert(!rh_rom_is_supported_filename(NULL));
    assert(rh_rom_system_name(RH_ROM_SYSTEM_NES)[0] == 'N');
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_GB), "gb") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_GBC), "gbc") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_NES), "nes") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_SMS), "sms") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_GG), "gg") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_NGP), "ngp") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_WONDERSWAN), "ws") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_GENESIS), "md") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_MSX), "msx") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_LYNX), "lnx") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_PCE), "pce") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_GW), "gw") == 0);
    assert(strcmp(rh_rom_system_app_name(RH_ROM_SYSTEM_COLECO), "col") == 0);
    assert(rh_rom_system_app_name(RH_ROM_SYSTEM_UNKNOWN) == NULL);
    assert(strcmp(rh_rom_system_name(RH_ROM_SYSTEM_GW), "Game & Watch") == 0);
    assert(strcmp(rh_rom_system_name(RH_ROM_SYSTEM_COLECO), "ColecoVision") == 0);
    assert(strcmp(rh_rom_system_name(RH_ROM_SYSTEM_NGP), "Neo Geo Pocket") == 0);
    assert(strcmp(rh_rom_system_name(RH_ROM_SYSTEM_WONDERSWAN), "WonderSwan") == 0);
    assert(strcmp(rh_rom_system_name(RH_ROM_SYSTEM_GENESIS), "Sega Mega Drive") == 0);
    assert(strcmp(rh_rom_system_name(RH_ROM_SYSTEM_MSX), "MSX") == 0);

    char temp[] = "/tmp/rh-roms-XXXXXX";
    char *dir = mkdtemp(temp);
    assert(dir != NULL);
    make_file(dir, "Mario.gb");
    make_file(dir, "Zelda.GBC");
    make_file(dir, "notes.txt");
    make_file(dir, ".hidden.nes");
    char nested[256];
    snprintf(nested, sizeof(nested), "%s/nes", dir);
    assert(mkdir(nested, 0775) == 0);
    make_file(nested, "Contra.nes");
    make_file(nested, "Contra.zip");
    char homebrew[512];
    snprintf(homebrew, sizeof(homebrew), "%s/homebrew", nested);
    assert(mkdir(homebrew, 0775) == 0);
    make_file(homebrew, "ContraHomebrew.zip");
    char col_dir[256];
    snprintf(col_dir, sizeof(col_dir), "%s/col", dir);
    assert(mkdir(col_dir, 0775) == 0);
    make_file(col_dir, "Box.rom");
    char gw_dir[256];
    snprintf(gw_dir, sizeof(gw_dir), "%s/gw", dir);
    assert(mkdir(gw_dir, 0775) == 0);
    make_file(gw_dir, "Watch.gw");
    make_file(gw_dir, "Watch.zip");

    rh_rom_entry_t entries[10];
    const size_t found = rh_rom_catalog_scan(dir, entries, 8);
    assert(found == 8);
    int saw_gb = 0, saw_gbc = 0, saw_nested_nes = 0, saw_zip_nes = 0;
    int saw_coleco_rom = 0, saw_gw_rom = 0, saw_nested_zip = 0, saw_gw_zip = 0;
    for (size_t i = 0; i < found; ++i) {
        if (strcmp(entries[i].filename, "Mario.gb") == 0 &&
            entries[i].system == RH_ROM_SYSTEM_GB) saw_gb = 1;
        if (strcmp(entries[i].filename, "Zelda.GBC") == 0 &&
            entries[i].system == RH_ROM_SYSTEM_GBC) saw_gbc = 1;
        if (strcmp(entries[i].filename, "nes/Contra.nes") == 0 &&
            entries[i].system == RH_ROM_SYSTEM_NES) saw_nested_nes = 1;
        if (strcmp(entries[i].filename, "nes/Contra.zip") == 0 &&
            entries[i].system == RH_ROM_SYSTEM_NES) saw_zip_nes = 1;
        if (strcmp(entries[i].filename, "nes/homebrew/ContraHomebrew.zip") == 0 &&
            entries[i].system == RH_ROM_SYSTEM_NES) saw_nested_zip = 1;
        if (strcmp(entries[i].filename, "gw/Watch.zip") == 0 &&
            entries[i].system == RH_ROM_SYSTEM_GW) saw_gw_zip = 1;
        if (strcmp(entries[i].filename, "col/Box.rom") == 0 &&
            entries[i].system == RH_ROM_SYSTEM_COLECO) saw_coleco_rom = 1;
        if (strcmp(entries[i].filename, "gw/Watch.gw") == 0 &&
            entries[i].system == RH_ROM_SYSTEM_GW) saw_gw_rom = 1;
    }
    assert(saw_gb && saw_gbc && saw_nested_nes && saw_zip_nes &&
           saw_coleco_rom && saw_gw_rom && saw_nested_zip && saw_gw_zip);

    rh_rom_entry_t nested_entry = {0};
    strcpy(nested_entry.filename, "nes/Contra.nes");
    nested_entry.system = RH_ROM_SYSTEM_NES;
    char full_path[256];
    assert(rh_rom_build_full_path("/sd/roms", &nested_entry,
                                  full_path, sizeof(full_path)) == 0);
    assert(strcmp(full_path, "/sd/roms/nes/Contra.nes") == 0);
    assert(rh_rom_build_full_path("/sd/roms/", &nested_entry,
                                  full_path, sizeof(full_path)) == 0);
    assert(strcmp(full_path, "/sd/roms/nes/Contra.nes") == 0);
    assert(rh_rom_build_full_path("sd/roms", &nested_entry,
                                  full_path, sizeof(full_path)) == -1);
    assert(rh_rom_build_full_path("/sd/roms", &nested_entry,
                                  full_path, 8) == -1);
    strcpy(nested_entry.filename, "../Contra.nes");
    assert(rh_rom_build_full_path("/sd/roms", &nested_entry,
                                  full_path, sizeof(full_path)) == -1);
    strcpy(nested_entry.filename, "nes\\Contra.nes");
    assert(rh_rom_build_full_path("/sd/roms", &nested_entry,
                                  full_path, sizeof(full_path)) == -1);
    assert(rh_rom_catalog_scan(dir, entries, 1) == 1);
    assert(rh_rom_catalog_scan(dir, entries, 0) == 0);

    char path[1024];
    const char *files[] = {"Mario.gb", "Zelda.GBC", "notes.txt", ".hidden.nes"};
    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
        snprintf(path, sizeof(path), "%s/%s", dir, files[i]);
        unlink(path);
    }
    snprintf(path, sizeof(path), "%s/ContraHomebrew.zip", homebrew);
    unlink(path);
    rmdir(homebrew);
    snprintf(path, sizeof(path), "%s/Contra.nes", nested);
    unlink(path);
    snprintf(path, sizeof(path), "%s/Contra.zip", nested);
    unlink(path);
    rmdir(nested);
    snprintf(path, sizeof(path), "%s/Box.rom", col_dir);
    unlink(path);
    rmdir(col_dir);
    snprintf(path, sizeof(path), "%s/Watch.gw", gw_dir);
    unlink(path);
    snprintf(path, sizeof(path), "%s/Watch.zip", gw_dir);
    unlink(path);
    rmdir(gw_dir);
    rmdir(dir);
    puts("ROM catalog tests passed");
    return 0;
}
