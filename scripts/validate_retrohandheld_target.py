#!/usr/bin/env python3
"""Fail-closed validation for the hardware-disabled RetroHandheld CI profile."""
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

def main():
    for path in (CONFIG, PROFILE, PIN):
        if not path.is_file() or path.stat().st_size == 0:
            fail(f"required profile file is missing or empty: {path.relative_to(ROOT)}")

    config = CONFIG.read_text(encoding="utf-8")
    profile = json.loads(PROFILE.read_text(encoding="utf-8"))
    pin = json.loads(PIN.read_text(encoding="utf-8"))

    required = {
        "RG_SCREEN_WIDTH": "480",
        "RG_SCREEN_HEIGHT": "320",
        "RH_HARDWARE_WIRING_CONFIRMED": "0",
        "RH_DISPLAY_TEST_ONLY": "0",
        "RH_TOUCH_TEST_ONLY": "0",
        "RH_TOUCH_ONLY_TEST": "0",
    }
    for macro, expected in required.items():
        match = re.search(rf"^\\s*#define\\s+{macro}\\s+([^/\\s]+)", config, re.M)
        if not match or match.group(1) != expected:
            fail(f"{macro} must be explicitly defined as {expected}")

    gpio_definitions = re.findall(r"^\\s*#define\\s+(RG_GPIO_[A-Z0-9_]+)\\s+([^/\\s]+)", config, re.M)
    if not gpio_definitions:
        fail("no peripheral GPIO definitions found; refusing an unverified profile")
    assigned = [(name, value) for name, value in gpio_definitions if value != "(-1)"]
    if assigned:
        fail("all peripheral GPIOs must remain unassigned (-1): " + ", ".join(f"{n}={v}" for n, v in assigned))

    if profile.get("gpio") != "UNASSIGNED" or profile.get("hardware_flash_allowed") is not False:
        fail("target.json must keep GPIO unassigned and hardware flashing prohibited")
    if profile.get("hardware_status") != "COMPILE_VALIDATION_ONLY":
        fail("target.json hardware_status must be COMPILE_VALIDATION_ONLY")
    if profile.get("touch", {}).get("enabled") is not False:
        fail("touch runtime must remain disabled")
    if profile.get("display", {}).get("controller") != "ILI9488" or profile.get("display", {}).get("interface") != "SPI":
        fail("expected ILI9488 SPI display profile")
    if profile.get("display", {}).get("width") != 480 or profile.get("display", {}).get("height") != 320:
        fail("expected 480x320 display geometry")

    if not re.fullmatch(r"[0-9a-f]{40}", pin.get("commit", "")):
        fail("upstream.json must pin an exact 40-character Git commit")
    if pin.get("license") != "GPL-2.0" or "github.com/ducalex/retro-go" not in pin.get("repository", ""):
        fail("upstream repository/license attribution is missing or unexpected")

    print(f"Validated hardware-disabled RetroHandheld profile; {len(gpio_definitions)} GPIO macros remain unassigned.")
    print(f"Upstream Retro-Go pin: {pin['commit']} ({pin['license']}).")

if __name__ == "__main__":
    main()
