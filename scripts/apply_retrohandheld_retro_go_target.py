#!/usr/bin/env python3
"""Apply the local RetroHandheld target overlay to the pinned Retro-Go checkout."""

from __future__ import annotations

import argparse
import json
import shutil
import subprocess
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[1]
PIN_FILE = REPO_ROOT / "retro-go-overlay" / "upstream.json"
TARGET_CONFIG = REPO_ROOT / "retro-go-overlay" / "target" / "retrohandheld" / "config.h"
DISPLAY_DRIVER = REPO_ROOT / "retro-go-overlay" / "drivers" / "display" / "retrohandheld_ili9488.h"
LOCAL_DRIVER_DIR = REPO_ROOT / "retro-go-overlay" / "idf-project" / "main"


def replace_once(path: Path, old: str, new: str, label: str) -> None:
    content = path.read_text(encoding="utf-8")
    if new in content:
        return
    if old not in content:
        raise SystemExit(f"Cannot apply {label}: expected upstream anchor not found in {path}")
    path.write_text(content.replace(old, new, 1), encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("upstream", type=Path, help="Path to the pinned Retro-Go checkout")
    args = parser.parse_args()

    upstream = args.upstream.resolve()
    pin = json.loads(PIN_FILE.read_text(encoding="utf-8"))
    actual_commit = subprocess.check_output(
        ["git", "-C", str(upstream), "rev-parse", "HEAD"], text=True
    ).strip()
    if actual_commit != pin["commit"]:
        raise SystemExit(
            f"Unexpected Retro-Go revision: expected {pin['commit']}, got {actual_commit}"
        )

    component = upstream / "components" / "retro-go"
    config_h = component / "config.h"
    display_c = component / "rg_display.c"
    component_cmake = component / "CMakeLists.txt"
    input_c = component / "rg_input.c"
    system_c = component / "rg_system.c"
    storage_c = component / "rg_storage.c"
    handy_system_h = upstream / "retro-core" / "components" / "handy" / "system.h"
    launcher_main = upstream / "launcher" / "main" / "main.c"
    launcher_gui = upstream / "launcher" / "main" / "gui.c"
    retro_gui = component / "rg_gui.c"
    retro_core_main = upstream / "retro-core" / "main"
    nes_main = retro_core_main / "main_nes.c"
    snes_main = retro_core_main / "main_snes.c"
    gbc_main = retro_core_main / "main_gbc.c"
    lynx_main = retro_core_main / "main_lynx.cpp"
    sms_main = retro_core_main / "main_sms.c"
    pce_main = retro_core_main / "main_pce.c"
    gw_main = retro_core_main / "main_gw.c"
    applications_c = upstream / "launcher" / "main" / "applications.c"
    snes9x_h = upstream / "retro-core" / "components" / "snes9x" / "src" / "snes9x.h"
    nes_state_c = upstream / "retro-core" / "components" / "nofrendo" / "nes" / "state.c"
    i2s_c = component / "drivers" / "audio" / "i2s.c"
    if not all(path.is_file() for path in (config_h, display_c, component_cmake, input_c, system_c, handy_system_h, snes9x_h, launcher_main, launcher_gui, retro_gui, nes_main, snes_main, gbc_main, lynx_main, sms_main, pce_main, gw_main, applications_c)):
        raise SystemExit("Pinned checkout is missing expected Retro-Go component files")

    if not nes_state_c.is_file():
        raise SystemExit("Pinned checkout is missing the Nofrendo NES save-state source")

    # Every launcher entry that targets the unified retro-core partition must
    # have a matching boot namespace route. Other partition labels are skipped
    # by rg_system_have_app() because this image intentionally has one app slot.
    import re

    registrations = re.findall(
        r'^\s*application\([^\n]*?,\s*"([^"]+)"\s*,[^\n]*?,\s*"([^"]+)"\s*,',
        applications_c.read_text(encoding="utf-8"),
        re.MULTILINE,
    )
    core_names = {name for name, partition in registrations if partition == "retro-core"}
    expected_core_names = {"nes", "snes", "gb", "gbc", "gw", "sms", "gg", "col", "pce", "lnx"}
    if core_names != expected_core_names:
        raise SystemExit(
            f"Unexpected Retro-Go retro-core registrations: {sorted(core_names)}; "
            f"expected {sorted(expected_core_names)}"
        )

    target_dir = component / "targets" / "retrohandheld"
    display_dir = component / "drivers" / "display"
    target_dir.mkdir(parents=True, exist_ok=True)
    display_dir.mkdir(parents=True, exist_ok=True)

    shutil.copyfile(TARGET_CONFIG, target_dir / "config.h")
    shutil.copyfile(DISPLAY_DRIVER, display_dir / "retrohandheld_ili9488.h")
    for filename in (
        "ili9488_spi.c",
        "ili9488_spi.h",
        "ili9488_spi_espidf.c",
        "ili9488_spi_espidf.h",
    ):
        shutil.copyfile(LOCAL_DRIVER_DIR / filename, display_dir / filename)

    replace_once(
        storage_c,
        'bool rg_storage_mkdir(const char *dir)\n{\n'
        '    CHECK_PATH(dir);\n\n'
        '    if (mkdir(dir, 0777) == 0)\n'
        '        return true;\n\n'
        '    // FIXME: Might want to stat to see if it\'s a dir\n'
        '    if (errno == EEXIST)\n'
        '        return true;\n\n'
        '    // Possibly missing some parents, try creating them\n'
        '    char *temp = strdup(dir);\n'
        '    for (char *p = temp + strlen(RG_STORAGE_ROOT) + 1; *p; p++)\n'
        '    {\n'
        '        if (*p == \'/\')\n'
        '        {\n'
        '            *p = 0;\n'
        '            if (strlen(temp) > 0)\n'
        '            {\n'
        '                mkdir(temp, 0777);\n'
        '            }\n'
        '            *p = \'/\';\n'
        '            while (*(p + 1) == \'/\')\n'
        '                p++;\n'
        '        }\n'
        '    }\n'
        '    free(temp);\n\n'
        '    // Finally try again\n'
        '    if (mkdir(dir, 0777) == 0)\n'
        '        return true;\n\n'
        '    return false;\n'
        '}\n',
        'bool rg_storage_mkdir(const char *dir)\n{\n'
        '    CHECK_PATH(dir);\n'
        '    const size_t root_len = strlen(RG_STORAGE_ROOT);\n'
        '    if (strncmp(dir, RG_STORAGE_ROOT, root_len) != 0 ||\n'
        '        (dir[root_len] != 0 && dir[root_len] != \'/\'))\n'
        '    {\n'
        '        RG_LOGE("mkdir path is outside storage root: \'%s\'", dir);\n'
        '        return false;\n'
        '    }\n\n'
        '    char *temp = strdup(dir);\n'
        '    if (!temp)\n'
        '        return false;\n\n'
        '    /* Create and verify each directory component; never treat EEXIST as proof\n'
        '     * that the existing path is actually a directory. */\n'
        '    for (char *p = temp + root_len + 1; ; ++p)\n'
        '    {\n'
        '        if (*p == \'/\' || *p == 0)\n'
        '        {\n'
        '            char saved = *p;\n'
        '            *p = 0;\n'
        '            if (mkdir(temp, 0777) != 0 && errno != EEXIST)\n'
        '            {\n'
        '                RG_LOGE("mkdir failed (%d): \'%s\'", errno, temp);\n'
        '                free(temp);\n'
        '                return false;\n'
        '            }\n'
        '            struct stat st;\n'
        '            if (stat(temp, &st) != 0 || !S_ISDIR(st.st_mode))\n'
        '            {\n'
        '                RG_LOGE("storage path is not a directory: \'%s\' (errno=%d)", temp, errno);\n'
        '                free(temp);\n'
        '                return false;\n'
        '            }\n'
        '            *p = saved;\n'
        '            if (saved == 0)\n'
        '                break;\n'
        '        }\n'
        '    }\n'
        '    free(temp);\n'
        '    return true;\n'
        '}\n',
        "verify and recursively create Retro-Go storage directories",
    )

    replace_once(
        storage_c,
        'bool rg_storage_write_file(const char *path, const void *data_ptr, size_t data_len, uint32_t flags)\n'
        '{\n'
        '    RG_ASSERT_ARG(data_ptr || !data_len);\n'
        '    CHECK_PATH(path);\n\n'
        '    // TODO: If atomic is true we should write to a temp file and only replace the target on success\n'
        '    FILE *fp = fopen(path, "wb");\n'
        '    if (!fp)\n'
        '    {\n'
        '        RG_LOGE("Fopen failed (%d): \'%s\'", errno, path);\n'
        '        return false;\n'
        '    }\n\n'
        '    if (data_len && !fwrite(data_ptr, data_len, 1, fp))\n'
        '    {\n'
        '        RG_LOGE("Fwrite failed (%d): \'%s\'", errno, path);\n'
        '        fclose(fp);\n'
        '        return false;\n'
        '    }\n\n'
        '    fclose(fp);\n'
        '    return true;\n'
        '}\n',
        'bool rg_storage_write_file(const char *path, const void *data_ptr, size_t data_len, uint32_t flags)\n'
        '{\n'
        '    RG_ASSERT_ARG(data_ptr || !data_len);\n'
        '    CHECK_PATH(path);\n\n'
        '    char temp_path[RG_PATH_MAX + 1];\n'
        '    const bool atomic_write = (flags & RG_FILE_ATOMIC_WRITE) != 0;\n'
        '    const char *write_path = path;\n'
        '    if (atomic_write)\n'
        '    {\n'
        '        const int n = snprintf(temp_path, sizeof(temp_path), "%.248s.tmp", path);\n'
        '        if (n < 0 || (size_t)n >= sizeof(temp_path))\n'
        '            return false;\n'
        '        write_path = temp_path;\n'
        '    }\n\n'
        '    FILE *fp = fopen(write_path, "wb");\n'
        '    if (!fp)\n'
        '    {\n'
        '        RG_LOGE("Fopen failed (%d): \'%s\'", errno, write_path);\n'
        '        return false;\n'
        '    }\n\n'
        '    bool write_ok = true;\n'
        '    if (data_len && fwrite(data_ptr, 1, data_len, fp) != data_len)\n'
        '    {\n'
        '        RG_LOGE("Fwrite failed (%d): \'%s\'", errno, write_path);\n'
        '        write_ok = false;\n'
        '    }\n'
        '    if (fflush(fp) != 0)\n'
        '        write_ok = false;\n'
        '    if (fclose(fp) != 0)\n'
        '        write_ok = false;\n\n'
        '    if (!write_ok)\n'
        '    {\n'
        '        if (atomic_write) remove(temp_path);\n'
        '        return false;\n'
        '    }\n\n'
        '    if (atomic_write && rename(temp_path, path) != 0)\n'
        '    {\n'
        '        /* FAT filesystems may not replace an existing destination. */\n'
        '        if (remove(path) != 0 || rename(temp_path, path) != 0)\n'
        '        {\n'
        '            RG_LOGE("Atomic rename failed (%d): \'%s\'", errno, path);\n'
        '            remove(temp_path);\n'
        '            return false;\n'
        '        }\n'
        '    }\n'
        '    return true;\n'
        '}\n',
        "write save/config files with checked flush/close and atomic replacement support",
    )

    replace_once(
        storage_c,
        '    esp_err_t err = spi_bus_initialize(RG_STORAGE_SDSPI_HOST, &bus_cfg, SPI_DMA_CH_AUTO);\n'
        '    if (err != ESP_OK) // check but do not abort, let esp_vfs_fat_sdspi_mount decide\n'
        '        RG_LOGW("SPI bus init failed (0x%x)", err);\n',
        '    esp_err_t err = spi_bus_initialize(RG_STORAGE_SDSPI_HOST, &bus_cfg, SPI_DMA_CH_AUTO);\n'
        '    if (err != ESP_OK)\n'
        '    {\n'
        '        RG_LOGE("SPI bus init failed: host=%d err=0x%x", RG_STORAGE_SDSPI_HOST, err);\n'
        '        return;\n'
        '    }\n'
        '    RG_LOGI("SPI bus initialized: host=%d", RG_STORAGE_SDSPI_HOST);\n',
        "stop SD-card mounting when SPI bus initialization fails",
    )
    replace_once(
        storage_c,
        '    error_code = (int)err;\n\n#elif defined(RG_STORAGE_SDMMC_HOST)',
        '    RG_LOGI("SD mount result: 0x%x", err);\n'
        '    error_code = (int)err;\n\n#elif defined(RG_STORAGE_SDMMC_HOST)',
        "log the final SD-card mount result",
    )

    replace_once(
        config_h,
        '#elif defined(RG_TARGET_ESP32_S3_DEVKIT)\n#include "targets/esp32-s3-devkit/config.h"',
        '#elif defined(RG_TARGET_RETROHANDHELD)\n#include "targets/retrohandheld/config.h"\n'
        '#elif defined(RG_TARGET_ESP32_S3_DEVKIT)\n#include "targets/esp32-s3-devkit/config.h"',
        "custom target selection",
    )
    replace_once(
        display_c,
        'bool rg_display_sync(bool block)\n{\n'
        '    while (block && rg_task_messages_waiting(display_task_queue))\n'
        '        continue; // We should probably yield?\n'
        '    return !rg_task_messages_waiting(display_task_queue);\n'
        '}\n',
        'bool rg_display_sync(bool block)\n{\n'
        '    /* Do not busy-spin while the SPI display worker drains queued frames.\n'
        '     * Yielding lets the display task run during settings transitions and\n'
        '     * full-screen redraws, avoiding CPU starvation/watchdog warnings. */\n'
        '    while (block && rg_task_messages_waiting(display_task_queue))\n'
        '        rg_task_yield();\n'
        '    return !rg_task_messages_waiting(display_task_queue);\n'
        '}\n',
        "yield while waiting for queued SPI display frames",
    )

    replace_once(
        display_c,
        '        .scaling = rg_settings_get_number(NS_APP, SETTING_SCALING, RG_DISPLAY_SCALING_FIT),',
        '        .scaling = rg_settings_get_number(NS_APP, SETTING_SCALING, RG_DISPLAY_SCALING_FULL),',
        "default to full-screen scaling",
    )
    replace_once(
        display_c,
        '        .filter = rg_settings_get_number(NS_APP, SETTING_FILTER, RG_DISPLAY_FILTER_BOTH),',
        '        .filter = rg_settings_get_number(NS_APP, SETTING_FILTER, RG_DISPLAY_FILTER_OFF),',
        "disable the expensive smoothing filter by default",
    )

    replace_once(
        display_c,
        '        .custom_zoom = rg_settings_get_number(NS_APP, SETTING_CUSTOM_ZOOM, 1.0),\n    };\n',
        '        .custom_zoom = rg_settings_get_number(NS_APP, SETTING_CUSTOM_ZOOM, 1.0),\n    };\n'
        '    /* Existing per-game settings can preserve the old costly filter.\n'
        '     * Force nearest-neighbour output on this SPI target; scaling remains\n'
        '     * configurable by the user. */\n'
        '    config.filter = RG_DISPLAY_FILTER_OFF;\n',
        "force the fast display filter off even when old settings are saved",
    )

    replace_once(
        display_c,
        '#define LCD_BUFFER_LENGTH (RG_SCREEN_WIDTH * 4) // In pixels',
        '/* Sixteen output lines reduce display-task batching overhead. With a 16,384-byte\n'
        ' * RGB666 DMA buffer, each block is sent in two queued chunks.\n'
        ' * Source line buffer: 15,360 bytes. */\n'
        '#define LCD_BUFFER_LENGTH (RG_SCREEN_WIDTH * 16) // In pixels',
        "batch sixteen display lines across two DMA chunks",
    )

    replace_once(
        display_c,
        '#if RG_SCREEN_DRIVER == 0 || RG_SCREEN_DRIVER == 1 /* ILI9341/ST7789 */\n'
        '#include "drivers/display/ili9341.h"',
        '#if RG_SCREEN_DRIVER == 2\n'
        '#include "drivers/display/retrohandheld_ili9488.h"\n'
        '#elif RG_SCREEN_DRIVER == 0 || RG_SCREEN_DRIVER == 1 /* ILI9341/ST7789 */\n'
        '#include "drivers/display/ili9341.h"',
        "restore proven RetroHandheld ILI9488 SPI driver with queued double-buffer DMA",
    )
    replace_once(
        input_c,
        '#include <math.h>',
        '#include <math.h>\n'
        '#if defined(RG_TARGET_RETROHANDHELD)\n'
        'extern void rh_retrohandheld_input_init(void);\n'
        'extern void rh_retrohandheld_input_deinit(void);\n'
        'extern uint32_t rh_retrohandheld_input_read(void);\n'
        '#endif\n',
        "RetroHandheld input adapter declarations",
    )
    replace_once(
        input_c,
        '    if (out)\n        *out = state;\n    return true;\n',
        '#if defined(RG_TARGET_RETROHANDHELD)\n'
        '    state |= rh_retrohandheld_input_read();\n'
        '#endif\n'
        '    if (out)\n        *out = state;\n    return true;\n',
        "RetroHandheld matrix and joystick polling hook",
    )
    replace_once(
        input_c,
        '    // The first read returns bogus data in some drivers, waste it.\n',
        '#if defined(RG_TARGET_RETROHANDHELD)\n'
        '    rh_retrohandheld_input_init();\n'
        '#endif\n'
        '    // The first read returns bogus data in some drivers, waste it.\n',
        "RetroHandheld input adapter initialization",
    )
    replace_once(
        input_c,
        '    input_task_running = false;\n    // while (gamepad_state != -1)\n    //     rg_task_yield();\n',
        '    input_task_running = false;\n'
        '    while (gamepad_state != -1)\n        rg_task_yield();\n'
        '#if defined(RG_TARGET_RETROHANDHELD)\n'
        '    rh_retrohandheld_input_deinit();\n'
        '#endif\n',
        "RetroHandheld input adapter shutdown",
    )

    replace_once(
        input_c,
        '        rg_task_delay(10);',
        '#if defined(RG_TARGET_RETROHANDHELD)\n'
        '        rg_task_delay(5); /* 5 ms scan for responsive controls. */\n'
        '#else\n'
        '        rg_task_delay(10);\n'
        '#endif',
        "poll RetroHandheld physical controls every 5 ms",
    )

    # Harden the NES (Nofrendo) save-state path used by titles such as SMB3.
    # Validate the complete SNSS block table before the loader mutates emulator RAM,
    # and report failed writes instead of accepting a truncated save as successful.
    replace_once(
        nes_state_c,
        '   fclose(file);\n\n   MESSAGE_INFO("state_save: Game saved!\\n");\n\n   return 0;\n',
        '   if (fflush(file) != 0)\n   {\n      MESSAGE_ERROR("state_save: fflush failed.\\n");\n      goto _error;\n   }\n   if (fclose(file) != 0)\n   {\n      MESSAGE_ERROR("state_save: fclose failed.\\n");\n      return -1;\n   }\n\n   MESSAGE_INFO("state_save: Game saved!\\n");\n\n   return 0;\n',
        "check NES save-state flush and close errors",
    )

    replace_once(
        nes_state_c,
        '   _fread(buffer, 8);\n\n   if (memcmp(buffer, "SNSS", 4) != 0)\n   {\n      MESSAGE_ERROR("state_load: file \'%s\' is not a save file.\\n", fn);\n      goto _error;\n   }\n\n   uint32 numberOfBlocks = swap32(*((uint32*)&buffer[4]));\n   uint32 nextBlock = 8;\n',
        '   _fread(buffer, 8);\n\n   if (memcmp(buffer, "SNSS", 4) != 0)\n   {\n      MESSAGE_ERROR("state_load: file \'%s\' is not a save file.\\n", fn);\n      goto _error;\n   }\n\n   uint32 numberOfBlocks = swap32(*((uint32*)&buffer[4]));\n   uint32 nextBlock = 8;\n   long fileSize = 0;\n   bool haveBase = false, haveInfo = false, haveSound = false;\n\n   /* Preflight every block before touching live emulator state. */\n   if (fseek(file, 0, SEEK_END) != 0 || (fileSize = ftell(file)) < 8 ||\n       fseek(file, 8, SEEK_SET) != 0 || numberOfBlocks > 32)\n      goto _error;\n\n   for (uint32 blk = 0; blk < numberOfBlocks; ++blk)\n   {\n      uint8 blockHeader[12];\n      uint32 blockLength;\n      if (nextBlock > (uint32)fileSize - 12 ||\n          fseek(file, (long)nextBlock, SEEK_SET) != 0 ||\n          fread(blockHeader, sizeof(blockHeader), 1, file) != 1)\n         goto _error;\n      blockLength = swap32(*((uint32 *)&blockHeader[8]));\n      if (blockLength > (uint32)fileSize - nextBlock - 12)\n         goto _error;\n      if (memcmp(blockHeader, "BASR", 4) == 0)\n      { if (blockLength != 0x1931) goto _error; haveBase = true; }\n      else if (memcmp(blockHeader, "INFO", 4) == 0)\n      { if (blockLength != 0x100) goto _error; haveInfo = true; }\n      else if (memcmp(blockHeader, "SOUN", 4) == 0)\n      { if (blockLength != 0x16) goto _error; haveSound = true; }\n      else if (memcmp(blockHeader, "MPRD", 4) == 0 && blockLength != 0x218)\n         goto _error;\n      nextBlock += 12 + blockLength;\n   }\n   if (!haveBase || !haveInfo || !haveSound || nextBlock != (uint32)fileSize)\n      goto _error;\n\n   /* Rewind to the first block only after the file passes validation. */\n   nextBlock = 8;\n',
        "preflight NES save-state structure before changing emulator memory",
    )

    # The upstream shared save manager can strand the previous state as .bak:
    # it ignores failure to move the old save, and its failure path attempts the
    # rollback in the wrong direction. Recover interrupted backups and restore the
    # old save if installing the new state fails. This protects every emulator.
    replace_once(
        system_c,
        '    if ((*app.handlers.saveState)(tempname(".new")))\n'
        '    {\n'
        '        rename(filename, tempname(".bak"));\n'
        '\n'
        '        if (rename(tempname(".new"), filename) == 0)\n'
        '        {\n'
        '            remove(tempname(".bak"));\n'
        '            success = true;\n'
        '        }\n'
        '    }\n'
        '\n'
        '    if (!success)\n'
        '    {\n'
        '        RG_LOGE("Save failed!\\n");\n'
        '        rename(filename, tempname(".bak"));\n'
        '        remove(tempname(".new"));\n'
        '        rg_gui_alert("Save failed", NULL);\n'
        '    }\n',
        '    /* Recover a previous save if an interrupted update left only the backup. */\n'
        '    bool recovery_failed = false;\n'
        '    if (!rg_storage_exists(filename) && rg_storage_exists(tempname(".bak")) &&\n'
        '        rename(tempname(".bak"), filename) != 0)\n'
        '    {\n'
        '        RG_LOGE("Unable to recover previous save backup: %s", filename);\n'
        '        recovery_failed = true;\n'
        '    }\n'
        '\n'
        '    if (!recovery_failed && (*app.handlers.saveState)(tempname(".new")))\n'
        '    {\n'
        '        bool had_previous = rg_storage_exists(filename);\n'
        '        bool previous_moved = false;\n'
        '        /* The new state is fully written first. Only then may an older backup\n'
        '         * be discarded; the current primary save remains untouched until its\n'
        '         * own move to .bak succeeds. */\n'
        '        bool backup_cleared = !rg_storage_exists(tempname(".bak")) ||\n'
        '                              remove(tempname(".bak")) == 0;\n'
        '        if (backup_cleared)\n'
        '        {\n'
        '            if (!had_previous)\n'
        '            {\n'
        '                if (rename(tempname(".new"), filename) == 0) success = true;\n'
        '            }\n'
        '            else if (rename(filename, tempname(".bak")) == 0)\n'
        '            {\n'
        '                previous_moved = true;\n'
        '                if (rename(tempname(".new"), filename) == 0)\n'
        '                {\n'
        '                    success = true;\n'
        '                    remove(tempname(".bak"));\n'
        '                }\n'
        '                else if (rename(tempname(".bak"), filename) != 0)\n'
        '                {\n'
        '                    RG_LOGE("CRITICAL: unable to restore previous save backup: %s", filename);\n'
        '                }\n'
        '            }\n'
        '            else\n'
        '                RG_LOGE("Unable to move existing save to backup: %s", filename);\n'
        '        }\n'
        '    }\n',
        "recover and safely roll back shared save-state transactions for all emulators",
    )

    replace_once(
        system_c,
        'rg_system_switch_app(RG_APP_LAUNCHER, 0, 0, 0);',
        'rg_system_switch_app(NULL, RG_APP_LAUNCHER, NULL, 0);',
        "return to launcher namespace without selecting a nonexistent launcher partition",
    )

    replace_once(
        system_c,
        '        // Save succeeded, let\'s take a pretty screenshot for the launcher!\n'
        '        char *filename = rg_emu_get_path(RG_PATH_SCREENSHOT + slot, app.romPath);\n'
        '        rg_emu_screenshot(filename, rg_display_get_width() / 2, 0);\n'
        '        free(filename);\n'
        '        emu_update_save_slot(slot);',
        '        /* Save-state previews are optional. Skip the emulator screenshot callback\n'
        '         * on this SPI target during Save/Save-and-Quit; the state file itself\n'
        '         * has already been written and renamed successfully. */\n'
        '        RG_LOGI("Save-state file committed; skipping optional preview screenshot.");\n'
        '        emu_update_save_slot(slot);',
        "skip optional emulator screenshot generation after save to protect Save and Quit",
    )

    replace_once(
        system_c,
        'update_boot_config(RG_APP_LAUNCHER, NULL, NULL, 0);',
        'update_boot_config(NULL, RG_APP_LAUNCHER, NULL, 0);',
        "keep startup-once return within the unified retro-core partition",
    )

    replace_once(
        system_c,
        '#if defined(ESP_PLATFORM)\n    // Check if the OTA settings are already correct, and if so do not call esp_ota_set_boot_partition\n',
        '#if defined(ESP_PLATFORM) && !defined(RG_TARGET_RETROHANDHELD)\n    // Check if the OTA settings are already correct, and if so do not call esp_ota_set_boot_partition\n',
        "skip OTA boot-partition switching for the single-image RetroHandheld launcher/emulator build",
    )

    replace_once(
        launcher_main,
        'app = rg_system_init(32000, &handlers, NULL);',
        'app = rg_system_reinit(32000, &handlers, NULL);',
        "reuse initialized Retro-Go system in unified launcher/emulator image",
    )

    replace_once(
        applications_c,
        'application("Nintendo Gameboy Advance", "gba", "gba zip", "gbsp", 0);',
        'application("Nintendo Gameboy Advance", "gba", "gba zip", "retro-core", 0);',
        "include gpSP as an app in the unified retro-core image",
    )

    replace_once(
        applications_c,
        'application("Nintendo Game & Watch", "gw", "gw", "retro-core", 0);',
        'application("Nintendo Game & Watch", "gw", "gw zip", "retro-core", 0);',
        "expose Game and Watch ZIP archives in the launcher browser",
    )

    replace_once(
        snes9x_h,
        '#include "port.h"',
        '#include "port.h"\n'
        '/* ESP-IDF defines BIT8/BIT16 as bit masks; Snes9x uses these names for CPU helpers. */\n'
        '#ifdef BIT8\n#undef BIT8\n#endif\n'
        '#ifdef BIT16\n#undef BIT16\n#endif',
        "Snes9x BIT8/BIT16 helper names versus ESP-IDF bit-mask macros",
    )

    replace_once(
        handy_system_h,
        '#include <rg_system.h>',
        '#include <rg_system.h>\n'
        '#ifdef PS\n'
        '#undef PS\n'
        '#endif',
        "Xtensa PS register macro conflict with Handy Lynx CPU class",
    )

    # The pinned I2S driver used a short-circuit expression to advance its DMA
    # buffer position. On the final sample, "i == count - 1" skipped ++pos,
    # so the final stereo frame was omitted from every submission (and a
    # one-frame submission wrote zero bytes). Advance after storing each frame.
    replace_once(
        i2s_c,
        '        if (i == count - 1 || ++pos == RG_COUNT(buffer))\n',
        '        ++pos;\n'
        '        if (i == count - 1 || pos == RG_COUNT(buffer))\n',
        "preserve the final stereo sample in each I2S DMA submission",
    )

    replace_once(
        component / "rg_audio.c",
        '    if (!audio.sink) // Default to first non-dummy if no match found\n'
        '        audio.sink = &sinks[1 % RG_COUNT(sinks)];\n',
        '    if (!audio.sink || audio.sink->driver == &rg_audio_driver_dummy)\n'
        '    {\n'
        '        /* RetroHandheld has no internal DAC or speaker output. Do not keep a saved\n'
        '         * Dummy selection: use the external MAX98357A I2S sink instead. */\n'
        '        audio.sink = &sinks[0];\n'
        '        for (size_t i = 1; i < RG_COUNT(sinks); ++i)\n'
        '        {\n'
        '            if (strcmp(sinks[i].driver->name, "i2s") == 0 && sinks[i].device == 1)\n'
        '            {\n'
        '                audio.sink = &sinks[i];\n'
        '                break;\n'
        '            }\n'
        '        }\n'
        '    }\n',
        "default to the external MAX98357A I2S audio sink",
    )

    replace_once(
        component_cmake,
        'set(COMPONENT_SRCDIRS ". drivers/audio fonts libs/netplay libs/lodepng")',
        'set(COMPONENT_SRCDIRS ". drivers/audio drivers/display fonts libs/netplay libs/lodepng")',
        "display driver source directory",
    )

    replace_once(
        component_cmake,
        'set(COMPONENT_REQUIRES "spi_flash fatfs app_update json nvs_flash esp_adc esp_timer esp_psram esp_wifi esp_http_client esp_driver_ledc driver")',
        'set(COMPONENT_REQUIRES "spi_flash fatfs app_update json nvs_flash esp_adc esp_timer esp_psram esp_wifi esp_http_client esp_driver_ledc driver lovyangfx")',
        "LovyanGFX dependency for the Retro-Go display component (ESP-IDF 5.3+)",
    )
    replace_once(
        component_cmake,
        'set(COMPONENT_REQUIRES "spi_flash fatfs app_update json nvs_flash esp_adc esp_timer esp_psram esp_wifi esp_http_client")',
        'set(COMPONENT_REQUIRES "spi_flash fatfs app_update json nvs_flash esp_adc esp_timer esp_psram esp_wifi esp_http_client lovyangfx")',
        "LovyanGFX dependency for the Retro-Go display component (ESP-IDF 5.0-5.2)",
    )
    replace_once(
        component_cmake,
        'set(COMPONENT_REQUIRES "spi_flash fatfs app_update esp_adc_cal json nvs_flash esp_wifi esp_http_client")',
        'set(COMPONENT_REQUIRES "spi_flash fatfs app_update esp_adc_cal json nvs_flash esp_wifi esp_http_client lovyangfx")',
        "LovyanGFX dependency for the Retro-Go display component (ESP-IDF 4.x)",
    )

    # The launcher polls held key state and also synthesizes repeats. Trigger
    # MENU/OPTION only on a newly pressed bit, so a held key cannot reopen the
    # dialog when another button changes or key repeat fires. Also avoid
    # flushing every launcher image cache when only volume/brightness changed.
    replace_once(
        launcher_main,
        '        if (joystick & (RG_KEY_MENU|RG_KEY_OPTION))\n'
        '        {\n'
        '            if (joystick == RG_KEY_MENU)\n'
        '                rg_gui_about_menu();\n'
        '            else\n'
        '                rg_gui_options_menu();\n'
        '\n'
        '            gui_update_theme();\n'
        '            gui_save_config();\n'
        '            rg_settings_commit();\n'
        '            redraw_pending = true;\n'
        '        }\n',
        '        /* Handle menu keys only on their rising edge. */\n'
        '        const uint32_t menu_pressed =\n'
        '            (joystick & ~prev_joystick) & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        if (menu_pressed)\n'
        '        {\n'
        '            char previous_theme[64] = {0};\n'
        '            const char *theme_before = rg_gui_get_theme_name();\n'
        '            if (theme_before)\n'
        '                snprintf(previous_theme, sizeof(previous_theme), "%s", theme_before);\n'
        '\n'
        '            if (menu_pressed & RG_KEY_MENU)\n'
        '                rg_gui_about_menu();\n'
        '            else\n'
        '                rg_gui_options_menu();\n'
        '\n'
        '            const char *theme_after = rg_gui_get_theme_name();\n'
        '            if (strcmp(previous_theme, theme_after ? theme_after : "") != 0)\n'
        '                gui_update_theme();\n'
        '\n'
        '            gui_save_config();\n'
        '            rg_settings_commit();\n'
        '            redraw_pending = true;\n'
        '        }\n',
        "trigger launcher menus on rising edges and refresh theme assets only after theme changes",
    )

    # Emulator frontends poll held key states in their frame loops. A long press
    # used to re-enter the modal menu every frame after the dialog's 1 s release
    # wait timed out. Convert MENU/OPTION to rising-edge menu actions per core.
    replace_once(
        nes_main,
        '        if (joystick & (RG_KEY_MENU|RG_KEY_OPTION))\n'
        '        {\n'
        '            if (joystick & RG_KEY_MENU)\n'
        '                rg_gui_game_menu();\n'
        '            else\n'
        '                rg_gui_options_menu();\n'
        '        }\n',
        '        static uint32_t menu_keys_prev = 0;\n'
        '        uint32_t menu_pressed = joystick & ~menu_keys_prev & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        menu_keys_prev = joystick & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        if (menu_pressed)\n'
        '        {\n'
        '            if (menu_pressed & RG_KEY_MENU)\n'
        '                rg_gui_game_menu();\n'
        '            else\n'
        '                rg_gui_options_menu();\n'
        '        }\n',
        "make NES menu hotkeys edge-triggered",
    )

    replace_once(
        gbc_main,
        '        if (joystick & (RG_KEY_MENU|RG_KEY_OPTION))\n'
        '        {\n'
        '            if (joystick & RG_KEY_MENU)\n'
        '            {\n'
        '                if (gnuboy_sram_dirty()) // save in case the user quits\n'
        '                    gnuboy_save_sram(sramFile, false);\n'
        '                rg_gui_game_menu();\n'
        '            }\n'
        '            else\n'
        '                rg_gui_options_menu();\n'
        '        }\n',
        '        static uint32_t menu_keys_prev = 0;\n'
        '        uint32_t menu_pressed = joystick & ~menu_keys_prev & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        menu_keys_prev = joystick & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        if (menu_pressed)\n'
        '        {\n'
        '            if (menu_pressed & RG_KEY_MENU)\n'
        '            {\n'
        '                if (gnuboy_sram_dirty()) // save in case the user quits\n'
        '                    gnuboy_save_sram(sramFile, false);\n'
        '                rg_gui_game_menu();\n'
        '            }\n'
        '            else\n'
        '                rg_gui_options_menu();\n'
        '        }\n',
        "make Game Boy menu hotkeys edge-triggered",
    )

    replace_once(
        lynx_main,
        '        if (joystick & (RG_KEY_MENU|RG_KEY_OPTION))\n'
        '        {\n'
        '            if (joystick & RG_KEY_MENU)\n'
        '                rg_gui_game_menu();\n'
        '            else\n'
        '                rg_gui_options_menu();\n'
        '        }\n',
        '        static uint32_t menu_keys_prev = 0;\n'
        '        uint32_t menu_pressed = joystick & ~menu_keys_prev & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        menu_keys_prev = joystick & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        if (menu_pressed)\n'
        '        {\n'
        '            if (menu_pressed & RG_KEY_MENU)\n'
        '                rg_gui_game_menu();\n'
        '            else\n'
        '                rg_gui_options_menu();\n'
        '        }\n',
        "make Lynx menu hotkeys edge-triggered",
    )

    replace_once(
        sms_main,
        '        if (joystick & (RG_KEY_MENU|RG_KEY_OPTION))\n'
        '        {\n'
        '            if (joystick & RG_KEY_MENU)\n'
        '                rg_gui_game_menu();\n'
        '            else\n'
        '                rg_gui_options_menu();\n'
        '            continue;\n'
        '        }\n',
        '        static uint32_t menu_keys_prev = 0;\n'
        '        uint32_t menu_pressed = joystick & ~menu_keys_prev & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        menu_keys_prev = joystick & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        if (menu_pressed)\n'
        '        {\n'
        '            if (menu_pressed & RG_KEY_MENU)\n'
        '                rg_gui_game_menu();\n'
        '            else\n'
        '                rg_gui_options_menu();\n'
        '            continue;\n'
        '        }\n',
        "make Master System/Game Gear menu hotkeys edge-triggered",
    )

    replace_once(
        pce_main,
        '    if (joystick & (RG_KEY_MENU|RG_KEY_OPTION))\n'
        '    {\n'
        '        emulationPaused = true;\n'
        '        if (joystick & RG_KEY_MENU)\n'
        '            rg_gui_game_menu();\n'
        '        else\n'
        '            rg_gui_options_menu();\n'
        '        emulationPaused = false;\n'
        '    }\n',
        '    static uint32_t menu_keys_prev = 0;\n'
        '    uint32_t menu_pressed = joystick & ~menu_keys_prev & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '    menu_keys_prev = joystick & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '    if (menu_pressed)\n'
        '    {\n'
        '        emulationPaused = true;\n'
        '        if (menu_pressed & RG_KEY_MENU)\n'
        '            rg_gui_game_menu();\n'
        '        else\n'
        '            rg_gui_options_menu();\n'
        '        emulationPaused = false;\n'
        '    }\n',
        "make PC Engine menu hotkeys edge-triggered",
    )

    replace_once(
        gw_main,
        '        if (joystick & RG_KEY_MENU)\n'
        '            rg_gui_game_menu();\n'
        '        else if (joystick & RG_KEY_OPTION)\n'
        '            rg_gui_options_menu();\n',
        '        static uint32_t menu_keys_prev = 0;\n'
        '        uint32_t menu_pressed = joystick & ~menu_keys_prev & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        menu_keys_prev = joystick & (RG_KEY_MENU | RG_KEY_OPTION);\n'
        '        if (menu_pressed & RG_KEY_MENU)\n'
        '            rg_gui_game_menu();\n'
        '        else if (menu_pressed & RG_KEY_OPTION)\n'
        '            rg_gui_options_menu();\n',
        "make Game and Watch menu hotkeys edge-triggered",
    )

    replace_once(
        snes_main,
        '        uint32_t joystick = rg_input_read_gamepad();\n',
        '        uint32_t joystick = rg_input_read_gamepad();\n'
        '        static bool option_was_down = false;\n',
        "track SNES OPTION key state outside the if/else chain",
    )

    replace_once(
        snes_main,
        '        else if (joystick & RG_KEY_OPTION)\n'
        '        {\n'
        '            rg_gui_options_menu();\n'
        '        }\n'
        '\n'
        '        menuPressed = joystick & RG_KEY_MENU;\n',
        '        else if ((joystick & RG_KEY_OPTION) && !option_was_down)\n'
        '        {\n'
        '            rg_gui_options_menu();\n'
        '        }\n'
        '        option_was_down = (joystick & RG_KEY_OPTION) != 0;\n'
        '\n'
        '        menuPressed = joystick & RG_KEY_MENU;\n',
        "make SNES Options hotkey edge-triggered",
    )

    # The pinned launcher currently commits the same settings several times:
    # rg_gui_options_menu() commits, gui_save_config() commits again, and the
    # launcher caller immediately commits a third time. On this SPI/SD target,
    # consolidate persistence to one commit after the menu has fully returned.
    replace_once(
        retro_gui,
        '    rg_gui_dialog(_("Options"), options, 0);\n'
        '    rg_settings_commit();\n\n'
        '    rg_audio_set_mute(false);\n'
        '}\n',
        '    rg_gui_dialog(_("Options"), options, 0);\n\n'
        '    rg_audio_set_mute(false);\n'
        '}\n',
        "defer shared options-menu settings commit to its caller",
    )

    replace_once(
        launcher_gui,
        '    for (int i = 0; i < gui.tabs_count; i++)\n'
        '        rg_settings_set_number(NS_APP, SETTING_HIDE_TAB(gui.tabs[i]->name), !gui.tabs[i]->enabled);\n'
        '    rg_settings_commit();\n'
        '}\n',
        '    for (int i = 0; i < gui.tabs_count; i++)\n'
        '        rg_settings_set_number(NS_APP, SETTING_HIDE_TAB(gui.tabs[i]->name), !gui.tabs[i]->enabled);\n'
        '}\n',
        "stage launcher settings without an intermediate SD-card commit",
    )

    replace_once(
        retro_gui,
        '        case 7000: rg_system_exit(); break;\n'
        '    }\n\n'
        '    rg_audio_set_mute(false);\n'
        '}\n',
        '        case 7000: rg_system_exit(); break;\n'
        '    }\n\n'
        '    /* Options/About can change settings. Commit once after the nested\n'
        '     * dialogs have returned, not while a callback is still active. */\n'
        '    if (sel == 5500 || sel == 6000)\n'
        '        rg_settings_commit();\n\n'
        '    rg_audio_set_mute(false);\n'
        '}\n',
        "commit in-game Options/About changes once after nested dialogs return",
    )

    # Keep MAX98357A/I2S audio playback intact, but remove the user-facing
    # volume setting from the options dialog. This only hides the menu entry;
    # it does not alter the audio driver, output routing, or PCM playback.
    replace_once(
        retro_gui,
        '        {0, _("Volume"),        "-", RG_DIALOG_FLAG_NORMAL, &volume_update_cb},\\n',
        '        /* Software volume menu disabled; MAX98357A audio output remains enabled. */\\n',
        "remove the software volume control menu entry while preserving audio playback",
    )

    print(f"Applied RetroHandheld target overlay to Retro-Go {actual_commit}")
    print("Target: RG_TARGET_RETROHANDHELD; display: ILI9488 SPI 480x320")
    print("Runtime: selected RetroHandheld peripheral profile is enabled; physical bring-up remains unverified.")


if __name__ == "__main__":
    main()
