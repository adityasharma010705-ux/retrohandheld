# RetroHandheld hardware bring-up

This repository is being prepared for an ESP32-S3 N16R8 handheld with a 480x320 SPI ILI9488 display. The current firmware outputs diagnostics and contains portable launcher/input logic. It is **not yet a playable Retro-Go port**.

## Before connecting anything

Do not connect modules using guessed GPIO numbers. The board's exact variant, module pinout, display breakout circuitry, and the actual wiring determine safe assignments. Keep all values in `include/pinmap.h` at `-1` until the physical connections are chosen and reviewed.

The touchscreen controller is identified as XPT2046 from the user's module information. The ILI9488 is the display controller; it is separate from the XPT2046 touch controller. The XPT2046 driver and SPI attachment code are present, but keep touch runtime disabled until the shared SPI wiring, chip-select/IRQ GPIOs, and coordinate calibration are verified.

The I/O expander part number is also unconfirmed. The earlier description "PCF8947" is not enough to select a driver or I2C address. Do not assume PCF8574. Identify the marking on the chip/module first.

## Bring-up order

1. Identify the exact ESP32-S3 board/module revision and verify its flash/PSRAM configuration.
2. Identify the TFT breakout pin labels and logic/power requirements. Connect only GND and a verified supply first; never assume the backlight pin is a logic input.
3. Select and document non-conflicting GPIOs for TFT SPI, SD SPI, I2C, four joystick ADC axes, buttons, and I2S.
4. Confirm whether TFT and microSD share an SPI host and verify each chip-select line.
5. Identify the touch controller and I/O expander chips, including I2C address straps and interrupt polarity.
6. Bring up the display alone, then SD, controls, expander, and audio individually.
7. Only after those tests pass, enable emulator launch and test ROM/save behavior.

## Current safe configuration

- All GPIO values: unassigned (`-1`).
- Touch: disabled.
- Expander type/address: unconfirmed.
- Hardware flashing: disabled by target profile.
- CI artifacts: diagnostics/scaffolds only; not a playable release image.

## What CI proves

CI compiles portable logic, validates the target profile, builds a diagnostic PlatformIO image, and compiles the pinned upstream Retro-Go component in an isolated ESP-IDF job. It does not prove the ILI9488 driver, touchscreen, SD card, controls, audio, or emulator runtime works on the physical handheld.

## Release gate

A hardware-ready release must include a real integrated application, the correct ESP-IDF bootloader/partition/application images and flash offsets, a build manifest, a verified pin map, and successful physical bring-up. Do not call a diagnostic image a final gaming firmware.
