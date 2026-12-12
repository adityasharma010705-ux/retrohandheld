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
        "RG_GPIO_LCD_MISO": "(-1)",
        "RG_GPIO_LCD_MOSI": "(-1)",
        "RG_GPIO_LCD_CLK": "(-1)",
        "RG_GPIO_LCD_CS": "(-1)",
        "RG_GPIO_LCD_DC": "(-1)",
        "RG_GPIO_LCD_RST": "(-1)",
        "RG_GPIO_TOUCH_CS": "(-1)",
        "RG_GPIO_SDSPI_MISO": "(-1)",
        "RG_GPIO_SDSPI_MOSI": "(-1)",
        "RG_GPIO_SDSPI_CLK": "(-1)",
        "RG_GPIO_SDSPI_CS": "(-1)",
        "RG_GPIO_PCF8574_SDA": "(-1)",
        "RG_GPIO_PCF8574_SCL": "(-1)",
        "RG_GPIO_JOYSTICK_L_SW": "(-1)",
        "RG_GPIO_JOYSTICK_R_SW": "(-1)",
        "RG_GPIO_SND_I2S_BCK": "(-1)",
        "RG_GPIO_SND_I2S_WS": "(-1)",
        "RG_GPIO_SND_I2S_DATA": "(-1)",
        "RG_ADC_JOYSTICK_LX": "(-1)",
        "RG_ADC_JOYSTICK_LY": "(-1)",
        "RG_ADC_JOYSTICK_RX": "(-1)",
        "RG_ADC_JOYSTICK_RY": "(-1)",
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
    if profile.get("hardware_status") != "GPIO_UNASSIGNED_HARDWARE_DISABLED":
        fail("target.json must describe assigned-but-disabled hardware")
    if profile.get("touch", {}).get("controller") != "XPT2046" or profile["touch"].get("enabled") is not False:
        fail("XPT2046 must be identified but runtime-disabled pending calibration")
    for bus in ("display_spi", "sd_spi", "i2c", "audio_i2s", "joysticks"):
        values = profile.get("gpio", {}).get(bus, {})
        if not values or any(value is not None for value in values.values()):
            fail(f"{bus} GPIOs must remain unassigned")
    if profile.get("input", {}).get("joystick_switch_gpio") != [None, None]:
        fail("joystick switch GPIOs must remain unassigned")
    if any(profile.get("audio", {}).get(key) is not None for key in
           ("bclk_gpio", "ws_gpio", "din_gpio")):
        fail("audio GPIOs must remain unassigned")

    if not re.fullmatch(r"[0-9a-f]{40}", pin.get("commit", "")):
        fail("upstream.json must pin an exact 40-character Git commit")
    if pin.get("license") != "GPL-2.0" or "github.com/ducalex/retro-go" not in pin.get("repository", ""):
        fail("upstream repository/license attribution is missing or unexpected")

    print("Validated all peripheral GPIOs are unassigned; touch and hardware activation remain disabled.")
    print(f"Upstream Retro-Go pin: {pin['commit']} ({pin['license']}).")

if __name__ == "__main__":
    main()
