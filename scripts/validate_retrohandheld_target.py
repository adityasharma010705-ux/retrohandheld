#!/usr/bin/env python3
"""Safety/consistency checks for the RetroHandheld Retro-Go target profile."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
profile = json.loads((ROOT / "retro-go-overlay/target.json").read_text())
pinmap = (ROOT / "include/pinmap.h").read_text()

assert profile["target"] == "retrohandheld"
assert profile["platform"] == "ESP32-S3"
assert profile["flash_mb"] == 16 and profile["psram_mb"] == 8
assert profile["display"]["controller"] == "ILI9488"
assert profile["display"]["interface"] == "SPI"
assert profile["display"]["width"] == 480 and profile["display"]["height"] == 320
assert profile["touch"]["enabled"] is False
assert profile["gpio"] == "UNASSIGNED"
assert profile["hardware_flash_allowed"] is False
assert profile["input"]["adc_axes"] == 4
assert profile["audio"]["codec"] == "MAX98357"

# Keep the starter pin map safe: all GPIO assignments must remain -1.
for line in pinmap.splitlines():
    stripped = line.strip()
    if stripped.startswith("#define") and any(name in stripped for name in (
        "_PIN", "GPIO", "I2S", "SD_", "TFT_", "TOUCH_", "JOY_", "I2C_"
    )):
        parts = stripped.split()
        if len(parts) >= 3 and parts[1] not in ("TFT_WIDTH", "TFT_HEIGHT"):
            value = parts[-1]
            if value not in ("-1", "SD_MISO_PIN", "SD_MOSI_PIN", "SD_SCK_PIN", "SD_CS_PIN",
                             "TFT_CS_PIN", "TFT_DC_PIN", "TFT_RST_PIN", "TOUCH_CS_PIN",
                             "TFT_BL_PIN"):
                # Allow macros that alias the intentionally-unassigned pins only.
                if not value.endswith("_PIN"):
                    raise SystemExit(f"GPIO safety check: unexpected assignment: {stripped}")

print("RetroHandheld profile validated; GPIOs remain unassigned and hardware flashing is disabled.")
