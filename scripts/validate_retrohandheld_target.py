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
assert profile["gpio"] == "USER_SELECTED_PROFILE_GATED"
assert profile["hardware_flash_allowed"] is False
assert profile["input"]["adc_axes"] == 4
assert profile["audio"]["codec"] == "MAX98357A"

# Candidate pin-map documentation must not contradict the supplied board photo
# or confuse ESP-IDF ADC channel enums with physical GPIO numbers.
pinmap_doc = (ROOT / "docs/esp32-s3-n16r8-pin-map.md").read_text()
assert "GPIO14" in pinmap_doc
assert "GPIO14 is not visibly broken out" not in pinmap_doc
assert "GPIO14 for SDA" in pinmap_doc
assert "ADC1_CHANNEL_0" in pinmap_doc and "ADC1_CHANNEL_1" in pinmap_doc
assert "ADC1_CHANNEL_3" in pinmap_doc and "ADC1_CHANNEL_4" in pinmap_doc
assert "A row/column matrix is not electrically equivalent" in pinmap_doc
assert "uses two PCF8574T expanders" in pinmap_doc

# Do not let metadata accidentally describe a scaffold as a playable release.
assert status["status"] == "display-only-bringup"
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

# The launcher must reuse the system initialized by the unified boot dispatcher.
overlay_script = (ROOT / "scripts/apply_retrohandheld_retro_go_target.py").read_text()
assert 'app = rg_system_init(32000, &handlers, NULL);' in overlay_script
assert 'app = rg_system_reinit(32000, &handlers, NULL);' in overlay_script
assert 'reuse initialized Retro-Go system in unified launcher/emulator image' in overlay_script
assert 'rg_system_switch_app(NULL, RG_APP_LAUNCHER, NULL, 0);' in overlay_script
assert 'update_boot_config(NULL, RG_APP_LAUNCHER, NULL, 0);' in overlay_script
cmake_main = (ROOT / "retro-go-overlay/idf-project/main/CMakeLists.txt").read_text()
assert 'COMPILE_DEFINITIONS "app_main=rh_retro_go_launcher_app_main"' in cmake_main
boot_source = (ROOT / "retro-go-overlay/idf-project/main/retrohandheld_boot.c").read_text()
assert 'rg_system_init(AUDIO_SAMPLE_RATE, NULL, NULL)' in boot_source
assert 'rh_retro_go_launcher_app_main();' in boot_source

# Keep the real dispatcher call graph linked even while hardware startup is gated.
app_main_source = (ROOT / "retro-go-overlay/idf-project/main/app_main.c").read_text()
assert "static void (* volatile s_retrohandheld_boot_entry)(void) = rh_retrohandheld_boot;" in app_main_source
assert "s_retrohandheld_boot_entry ?" in app_main_source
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

# The target must remain electrically inert until the exact carrier and
# peripheral wiring are reviewed. Check every hardware GPIO macro, not just
# the legacy PlatformIO pinmap, so a future edit cannot accidentally enable
# a guessed pin in the Retro-Go target profile.
assert "#define RH_HARDWARE_WIRING_CONFIRMED 0" in target_config
hardware_gpio_macros = (
    "RG_GPIO_LCD_MISO", "RG_GPIO_LCD_MOSI", "RG_GPIO_LCD_CLK",
    "RG_GPIO_LCD_CS", "RG_GPIO_LCD_DC", "RG_GPIO_LCD_RST",
    "RG_GPIO_LCD_BCKL",
    "RG_GPIO_SDSPI_MISO", "RG_GPIO_SDSPI_MOSI",
    "RG_GPIO_SDSPI_CLK", "RG_GPIO_SDSPI_CS",
    "RG_GPIO_PCF8574_SDA", "RG_GPIO_PCF8574_SCL",
    "RG_GPIO_BTN_UP", "RG_GPIO_BTN_DOWN", "RG_GPIO_BTN_LEFT", "RG_GPIO_BTN_RIGHT",
    "RG_GPIO_BTN_A", "RG_GPIO_BTN_B", "RG_GPIO_BTN_X", "RG_GPIO_BTN_Y",
    "RG_GPIO_BTN_L1", "RG_GPIO_BTN_L2", "RG_GPIO_BTN_R1", "RG_GPIO_BTN_R2",
    "RG_GPIO_BTN_L3", "RG_GPIO_BTN_R3", "RG_GPIO_BTN_START", "RG_GPIO_BTN_SELECT",
    "RG_GPIO_BTN_VOLUME_DOWN", "RG_GPIO_BTN_VOLUME_UP",
    "RG_ADC_JOYSTICK_LX", "RG_ADC_JOYSTICK_LY",
    "RG_ADC_JOYSTICK_RX", "RG_ADC_JOYSTICK_RY",
    "RG_GPIO_SND_I2S_BCK", "RG_GPIO_SND_I2S_WS",
    "RG_GPIO_SND_I2S_DATA",
)
assert "#define RH_DISPLAY_TEST_ONLY 1" in target_config
assert "#define RH_TOUCH_TEST_ONLY 1" in target_config
assert "#define RH_TOUCH_ONLY_TEST 0" in target_config
assert "#define RH_HARDWARE_WIRING_CONFIRMED 0" in target_config
# Stage-1 diagnostic may initialize only the explicitly mapped TFT and touch
# signals. SD pins are documented but remain unused because app_main enters
# the diagnostic branch before the Retro-Go storage/runtime path.
allowed_diagnostic_pins = {
    "RG_GPIO_LCD_MISO": "13", "RG_GPIO_LCD_MOSI": "11",
    "RG_GPIO_LCD_CLK": "12", "RG_GPIO_LCD_CS": "10",
    "RG_GPIO_LCD_DC": "9", "RG_GPIO_LCD_RST": "8",
    "RG_GPIO_TOUCH_CS": "7",
}
for macro, value in allowed_diagnostic_pins.items():
    assert re.search(rf"^#define\s+{macro}\s+{re.escape(value)}(?:\s|$)", target_config, re.MULTILINE), (
        f"Stage-1 diagnostic pin mismatch: {macro} must be {value}"
    )
# The user's selected profile is recorded, but RH_HARDWARE_WIRING_CONFIRMED=0
# keeps every non-display runtime peripheral electrically inactive. Validate
# the exact values rather than incorrectly requiring all selected pins to be -1.
expected_profile_pins = {
    "RG_GPIO_LCD_MISO": "13", "RG_GPIO_LCD_MOSI": "11",
    "RG_GPIO_LCD_CLK": "12", "RG_GPIO_LCD_CS": "10",
    "RG_GPIO_LCD_DC": "9", "RG_GPIO_LCD_RST": "8",
    "RG_GPIO_LCD_BCKL": "(-1)",
    "RG_GPIO_SDSPI_MISO": "39", "RG_GPIO_SDSPI_MOSI": "40",
    "RG_GPIO_SDSPI_CLK": "38", "RG_GPIO_SDSPI_CS": "41",
    "RG_GPIO_PCF8574_SDA": "6", "RG_GPIO_PCF8574_SCL": "21",
    "RG_GPIO_BTN_UP": "(-1)", "RG_GPIO_BTN_DOWN": "(-1)",
    "RG_GPIO_BTN_LEFT": "(-1)", "RG_GPIO_BTN_RIGHT": "(-1)",
    "RG_GPIO_BTN_A": "(-1)", "RG_GPIO_BTN_B": "(-1)",
    "RG_GPIO_BTN_X": "(-1)", "RG_GPIO_BTN_Y": "(-1)",
    "RG_GPIO_BTN_L1": "(-1)", "RG_GPIO_BTN_L2": "(-1)",
    "RG_GPIO_BTN_R1": "(-1)", "RG_GPIO_BTN_R2": "(-1)",
    "RG_GPIO_BTN_L3": "(-1)", "RG_GPIO_BTN_R3": "(-1)",
    "RG_GPIO_BTN_START": "(-1)", "RG_GPIO_BTN_SELECT": "(-1)",
    "RG_GPIO_BTN_VOLUME_DOWN": "(-1)", "RG_GPIO_BTN_VOLUME_UP": "(-1)",
    "RG_ADC_JOYSTICK_LX": "ADC_CHANNEL_0",
    "RG_ADC_JOYSTICK_LY": "ADC_CHANNEL_1",
    "RG_ADC_JOYSTICK_RX": "ADC_CHANNEL_3",
    "RG_ADC_JOYSTICK_RY": "ADC_CHANNEL_4",
    "RG_GPIO_SND_I2S_BCK": "16", "RG_GPIO_SND_I2S_WS": "17",
    "RG_GPIO_SND_I2S_DATA": "18",
}
for macro, value in expected_profile_pins.items():
    assert re.search(rf"^#define\\s+{macro}\\s+{re.escape(value)}(?:\\s|$)", target_config, re.MULTILINE), (
        f"Selected pin profile mismatch: {macro} must be {value}"
    )

assert "#define RG_PCF8574_ADDR_1 0x20" in target_config
assert "#define RG_PCF8574_ADDR_2 0x21" in target_config
assert "#define RG_PCF8574_CLOCK_HZ 100000" in target_config
assert "#define RG_SCREEN_HOST SPI2_HOST" in target_config
assert "#define RG_STORAGE_SDSPI_HOST SPI3_HOST" in target_config

input_adapter = (ROOT / "retro-go-overlay/idf-project/main/retrohandheld_input_adapter.c").read_text()
assert "rh_pcf8574_samples_to_buttons(" in input_adapter
assert "const int expander1_ok =" in input_adapter
assert "const int expander2_ok =" in input_adapter
assert "if (s_ready)" in input_adapter
assert '#define RG_STORAGE_ROOT "/sd"' in target_config
assert "#define RG_STORAGE_SDSPI_HOST SPI3_HOST" in target_config
assert "#define RG_SCREEN_HOST SPI2_HOST" in target_config
retro_go_storage = storage_service.split("if (!config || !launcher)", 1)[1].split("#else", 1)[0]
assert "rg_storage_init()" in retro_go_storage
assert "esp_err_t err = rh_sd_card_mount(config);" not in retro_go_storage
assert "format_if_mount_failed" not in storage_service

# Only the staged TFT + XPT2046 diagnostic is enabled. It must take precedence
# over the full console runtime, leaving SD, controls, joysticks and audio idle.
assert "#define RH_DISPLAY_TEST_ONLY 1" in target_config
assert "#define RH_TOUCH_TEST_ONLY 1" in target_config
assert "#define RH_TOUCH_ONLY_TEST 0" in target_config
assert app_main_source.index("#elif defined(RETRO_GO) && RH_DISPLAY_TEST_ONLY") < app_main_source.index("#elif defined(RETRO_GO) && RH_HARDWARE_WIRING_CONFIRMED")
assert "run_display_colour_test()" in app_main_source
assert "rh_ili9488_spi_adapter_init(&adapter, &config)" in app_main_source
assert "rh_ili9488_set_window(&display" in app_main_source
assert "rh_ili9488_write_pixels(&display" in app_main_source
assert "RH_HARDWARE_WIRING_CONFIRMED 0" in target_config

print("Target validated: ESP32-S3 N16R8 / ILI9488 480x320. Stage-1 TFT + XPT2046 diagnostics only; SD, controls, joysticks, audio and full runtime remain disabled. Hardware validation and release flashing remain pending.")
