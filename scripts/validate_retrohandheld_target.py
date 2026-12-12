#!/usr/bin/env python3
"""Validate the assigned-but-hardware-disabled RetroHandheld candidate profile."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CONFIG = ROOT / "retro-go-overlay/target/retrohandheld/config.h"
PROFILE = ROOT / "retro-go-overlay/target.json"
PIN = ROOT / "retro-go-overlay/upstream.json"

def fail(message):
    print(f"ERROR: {message}", file=sys.stderr)
    raise SystemExit(1)

def macro_value(config, name):
    match = re.search(rf"^\s*#define\s+{re.escape(name)}\s+([^/\s]+)", config, re.M)
    if not match:
        fail(f"{name} is not explicitly defined")
    return match.group(1)

def main():
    for path in (CONFIG, PROFILE, PIN):
        if not path.is_file() or path.stat().st_size == 0:
            fail(f"required profile file is missing or empty: {path.relative_to(ROOT)}")

    config = CONFIG.read_text(encoding="utf-8")
    profile = json.loads(PROFILE.read_text(encoding="utf-8"))
    pin = json.loads(PIN.read_text(encoding="utf-8"))

    expected = {
        "RG_SCREEN_WIDTH": "480", "RG_SCREEN_HEIGHT": "320",
        "RH_HARDWARE_WIRING_CONFIRMED": "0",
        "RH_DISPLAY_TEST_ONLY": "0", "RH_TOUCH_TEST_ONLY": "0",
        "RH_TOUCH_ONLY_TEST": "0",
        "RG_GPIO_LCD_MISO": "13", "RG_GPIO_LCD_MOSI": "11",
        "RG_GPIO_LCD_CLK": "12", "RG_GPIO_LCD_CS": "10",
        "RG_GPIO_LCD_DC": "9", "RG_GPIO_LCD_RST": "8",
        "RG_GPIO_TOUCH_CS": "7",
        "RG_GPIO_SDSPI_MISO": "39", "RG_GPIO_SDSPI_MOSI": "40",
        "RG_GPIO_SDSPI_CLK": "38", "RG_GPIO_SDSPI_CS": "41",
        "RG_GPIO_PCF8574_SDA": "6", "RG_GPIO_PCF8574_SCL": "21",
        "RG_GPIO_SND_I2S_BCK": "16", "RG_GPIO_SND_I2S_WS": "17",
        "RG_GPIO_SND_I2S_DATA": "18",
        "RG_GPIO_JOYSTICK_L_SW": "14", "RG_GPIO_JOYSTICK_R_SW": "15",
        "RH_JOYSTICK_L_INVERT_X": "1", "RH_JOYSTICK_L_INVERT_Y": "1",
        "RH_JOYSTICK_R_INVERT_X": "0", "RH_JOYSTICK_R_INVERT_Y": "1",
    }
    for name, value in expected.items():
        actual = macro_value(config, name)
        if actual != value:
            fail(f"{name} must be {value}, found {actual}")

    if profile.get("gpio", {}).get("usb_native") != {
        "d_minus": 19, "d_plus": 20, "reserved": True
    }:
        fail("native USB GPIO19/20 must remain reserved")
    if profile.get("hardware_flash_allowed") is not False:
        fail("hardware flashing must remain prohibited")
    if profile.get("hardware_status") != "PINMAP_CONFIGURED_HARDWARE_DISABLED":
        fail("target.json must describe assigned-but-disabled hardware")
    if profile.get("touch", {}).get("controller") != "XPT2046" or profile["touch"].get("enabled") is not False:
        fail("XPT2046 must be identified but runtime-disabled pending calibration")
    if profile.get("gpio", {}).get("display_spi") != {
        "sck": 12, "mosi": 11, "miso": 13, "cs": 10, "dc": 9,
        "reset": 8, "touch_cs": 7
    }:
        fail("display/touch candidate pin map does not match target config")
    if profile.get("gpio", {}).get("sd_spi") != {
        "sck": 38, "miso": 39, "mosi": 40, "cs": 41
    }:
        fail("SD SPI candidate pin map does not match target config")

    if not re.fullmatch(r"[0-9a-f]{40}", pin.get("commit", "")):
        fail("upstream.json must pin an exact 40-character Git commit")
    if pin.get("license") != "GPL-2.0" or "github.com/ducalex/retro-go" not in pin.get("repository", ""):
        fail("upstream repository/license attribution is missing or unexpected")

    print("Validated complete candidate GPIO map; hardware activation and flashing remain disabled.")
    print(f"Upstream Retro-Go pin: {pin['commit']} ({pin['license']}).")

if __name__ == "__main__":
    main()
