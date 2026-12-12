# Retro-Go RetroHandheld target overlay

This branch integrates a custom Retro-Go ESP-IDF target for the ESP32-S3 N16R8 handheld. Upstream source is fetched at the immutable commit in `upstream.json`; the overlay preserves the upstream GPL-2.0 notices and component-specific license notices.

## Current target

- ESP32-S3 N16R8, 16 MB flash / 8 MB PSRAM.
- 480×320 SPI ILI9488 display driver bridge.
- XPT2046 touch protocol/adapter; runtime remains disabled pending final wiring and calibration.
- Two analog joysticks with four ADC axes and two active-low stick switches.
- Two PCF8574T expanders at 0x20 and 0x21 for the 16 independent console buttons.
- MAX98357A external I2S DAC path using Retro-Go's upstream audio lifecycle.
- microSD storage owned by Retro-Go's filesystem/storage subsystem.
- Native USB GPIO19/20 reserved. Wired USB HID gamepad mode remains a separate unimplemented application stage.

## Candidate GPIO map

The user authorized assigning candidate pins; see [the complete wiring map](../docs/production-candidate-wiring-map.md). The target config records these candidates, but `RH_HARDWARE_WIRING_CONFIRMED=0` keeps peripheral runtime disabled. This is deliberate: a software pin assignment does not prove that the assembled wires, module voltage levels, backlight circuit, SD routing or speaker connections are correct.

## Build and validation

GitHub Actions performs:
1. Host tests for launcher, ROM catalog, input mapping, joystick pipeline, ILI9488, XPT2046 and peripheral adapters.
2. ESP-IDF scaffold compilation.
3. Pinned upstream Retro-Go custom-target compilation and image/partition-size checks.

A passing CI job proves source/build consistency only. It does not prove display output, touch calibration, SD mounting, button behavior, joystick orientation, audio output, USB HID enumeration, battery safety or emulator performance on the physical handheld.

## Release boundary

Do not flash the current hardware-disabled CI artifacts as a finished console image. Production activation requires checking the physical wiring against the candidate map, confirming module electrical requirements, calibrating the touch panel and joystick centers/polarity, and validating each peripheral on the assembled board. USB HID mode also requires its own TinyUSB descriptor, lifecycle and host-enumeration tests.
