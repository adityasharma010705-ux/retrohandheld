#!/usr/bin/env python3
"""Safety/consistency checks for the RetroHandheld target profile."""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
profile = json.loads((ROOT / "retro-go-overlay/target.json").read_text())
status = json.loads((ROOT / "retro-go-overlay/firmware-status.json").read_text())
pinmap = (ROOT / "include/pinmap.h").read_text()

assert profile["target"] == "retrohandheld"
assert profile["platform"] == "ESP32-S3"
assert profile["flash_mb"] == 16 and profile["psram_mb"] == 8
assert profile["display"]["controller"] == "ILI9488"
assert profile["display"]["interface"] == "SPI"
assert profile["display"]["width"] == 480 and profile["display"]["height"] == 320
assert profile["touch"]["controller"] == "XPT2046"
assert profile["touch"]["enabled"] is False
assert profile["gpio"] == "UNASSIGNED"
assert profile["hardware_flash_allowed"] is False
assert profile["input"]["adc_axes"] == 4
assert profile["audio"]["codec"] == "MAX98357A"

# Do not let metadata accidentally describe a scaffold as a playable release.
assert status["status"] == "software-scaffold-only"
assert status["playable"] is False
assert status["hardware_tested"] is False
assert status["gpio_assigned"] is False
assert status["hardware_flash_allowed"] is False
integration_note = status["upstream_retro_go"]["integration"]
assert "compile" in integration_note.lower()
assert any(term in integration_note.lower() for term in ("not yet", "not wired", "remains gated"))

expected_pins = {
    "TFT_CS_PIN", "TFT_DC_PIN", "TFT_RST_PIN", "TFT_BL_PIN",
    "SD_CS_PIN", "SD_SCK_PIN", "SD_MOSI_PIN", "SD_MISO_PIN",
    "TOUCH_CS_PIN", "TOUCH_IRQ_PIN",
    "BTN_ROW0_PIN", "BTN_ROW1_PIN", "BTN_ROW2_PIN", "BTN_ROW3_PIN",
    "BTN_COL0_PIN", "BTN_COL1_PIN", "BTN_COL2_PIN", "BTN_COL3_PIN",
    "JOY_L_X_PIN", "JOY_L_Y_PIN", "JOY_R_X_PIN", "JOY_R_Y_PIN",
    "I2S_BCLK_PIN", "I2S_LRCLK_PIN", "I2S_DOUT_PIN",
}
defines = dict(re.findall(r"^\s*#define\s+(\w+)\s+([^\s/]+)", pinmap, re.MULTILINE))
missing = expected_pins - defines.keys()
if missing:
    raise SystemExit(f"GPIO safety check: missing pin defines: {sorted(missing)}")
assigned = {name: defines[name] for name in expected_pins if defines[name] != "-1"}
if assigned:
    raise SystemExit(f"GPIO safety check: GPIO assignments are not approved: {assigned}")

# Unified Retro-Go image must keep launcher and emulator namespaces in one app partition.
boot_dispatch = ROOT / "retro-go-overlay/idf-project/main/retrohandheld_boot.c"
dispatch_map = ROOT / "retro-go-overlay/idf-project/main/retrohandheld_core_dispatch.c"
partition_table = (ROOT / "retro-go-overlay/idf-project/partitions.csv").read_text()
assert boot_dispatch.exists() and dispatch_map.exists()
for namespace in ('"gb"', '"gbc"', '"nes"', '"sms"', '"gg"', '"col"', '"pce"', '"gw"', '"snes"', '"lnx"'):
    assert namespace in dispatch_map.read_text()
assert re.search(r"^retro-core\s*,\s*app\s*,\s*factory\s*,\s*0x10000\s*,\s*0xFF0000", partition_table, re.MULTILINE)

# Keep the real dispatcher call graph linked even while hardware startup is gated.
app_main_source = (ROOT / "retro-go-overlay/idf-project/main/app_main.c").read_text()
assert "static void (* volatile s_retrohandheld_boot_entry)(void) = rh_retrohandheld_boot;" in app_main_source
assert "s_retrohandheld_boot_entry != NULL" in app_main_source
assert "s_retrohandheld_boot_entry();" in app_main_source
assert '#include "retrohandheld_input_adapter.h"' in app_main_source
assert "s_input_init_entry)(void) = rh_retrohandheld_input_init" in app_main_source
assert "s_input_deinit_entry)(void) = rh_retrohandheld_input_deinit" in app_main_source
assert "s_input_read_entry)(void) = rh_retrohandheld_input_read" in app_main_source
assert '#include "ili9488_spi_espidf.h"' in app_main_source
assert "s_display_adapter_init_entry" in app_main_source
assert "s_display_init_entry" in app_main_source

# SD storage is owned by Retro-Go in the unified firmware; never mount it twice.
target_config = (ROOT / "retro-go-overlay/target/retrohandheld/config.h").read_text()
storage_service = (ROOT / "retro-go-overlay/idf-project/main/storage_service.c").read_text()
assert '#define RG_STORAGE_ROOT "/sd"' in target_config
assert "#define RG_STORAGE_SDSPI_HOST SPI3_HOST" in target_config
assert "#define RG_SCREEN_HOST SPI2_HOST" in target_config
retro_go_storage = storage_service.split("if (!config || !launcher)", 1)[1].split("#else", 1)[0]
assert "rg_storage_init()" in retro_go_storage
assert "esp_err_t err = rh_sd_card_mount(config);" not in retro_go_storage
assert "format_if_mount_failed" not in storage_service

# The display transport scaffold must exist, but must remain uninitialized at boot.
display_core = ROOT / "retro-go-overlay/idf-project/main/ili9488_spi.c"
display_adapter = ROOT / "retro-go-overlay/idf-project/main/ili9488_spi_espidf.c"
app_main = (ROOT / "retro-go-overlay/idf-project/main/app_main.c").read_text()
assert display_core.exists() and display_adapter.exists()
assert "rh_ili9488_spi_adapter_init(" not in app_main

print("Target validated: ESP32-S3 N16R8 / ILI9488 480x320. Display, touch, storage, matrix and audio adapters are scaffolds; GPIOs and hardware flashing remain unassigned.")
