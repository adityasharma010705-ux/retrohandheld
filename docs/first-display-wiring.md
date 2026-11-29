# First display wiring — YD-ESP32-S3 N16R8 + ILI9488

Status: **proposed wiring reference only**. This is not a verified photograph of the user's individual boards, and it does not authorize flashing. Check the silkscreen labels and module revision before connecting power.

## Display-only connection

This mapping follows the YD-ESP32-S3 board's documented SPI2/HSPI example and the common 14-pin ILI9488 SPI module pinout.

| ILI9488 module pin | YD-ESP32-S3 connection | Notes |
|---|---|---|
| VCC | 3V3 | Module family documentation lists 3.3–5 V input; use 3V3 for the first low-risk test. |
| GND | GND | Common ground is required. |
| CS | GPIO10 | LCD chip select |
| RESET / RST | GPIO8 | LCD reset |
| DC / RS | GPIO9 | Data/command |
| SDI / MOSI | GPIO11 | SPI controller-to-display data |
| SCK | GPIO12 | SPI clock |
| LED | 3V3 | Backlight always on; only if the module's LED pin is documented as active-high/3.3-V compatible |
| SDO / MISO | GPIO13 | Optional for a write-only display test; connect for reads if needed |

**Do not connect the touch or microSD pins for the first display-only test.** Their signals can be added after the LCD works. If the board or display silkscreen differs from this table, stop and send a clear photo before wiring.

## Before power-on

1. Confirm the board is marked YD-ESP32-S3 and the module connector labels match the table.
2. Keep USB unplugged while wiring.
3. Check for shorts between 3V3 and GND.
4. Do not connect any 5-V signal to an ESP32-S3 GPIO. ESP32-S3 GPIO is 3.3-V logic.
5. Leave touch, SD, joysticks, audio and buttons disconnected for this first test.
6. Only after wiring is inspected should the firmware pin map be changed and the display test flashed.

## Firmware safety

`include/pinmap.h` intentionally remains all `-1` until the actual wiring is confirmed. This prevents TFT initialization with guessed pins. CI passing only proves the project compiles; it does not prove the physical display works.

## References

- YD-ESP32-S3 board pinout and SPI2/HSPI example: https://github.com/profharris/YD-ESP32-S3_ESP32-S3-WROOM-1_Dev
- YD-ESP32-S3 N16R8 board overview: https://circuitpython.org/board/yd_esp32_s3_n16r8/
- ILI9488 3.5-inch SPI module interface definition: https://www.lcdwiki.com/3.5inch_SPI_Module_ILI9488_SKU:MSP3520
