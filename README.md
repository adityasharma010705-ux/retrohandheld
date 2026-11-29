# RetroHandheld (ESP32-S3)

Hardware bring-up project for the planned ESP32-S3 N16R8 handheld.

## Current stage
This repository begins with a **hardware test scaffold**, not a finished Retro-Go emulator build. It is designed to build in GitHub Actions and will grow into the console firmware after the exact board and wiring are confirmed.

## Target hardware
- ESP32-S3 N16R8 (16 MB flash / 8 MB PSRAM; exact module/board pinout must be verified)
- 480×320 SPI TFT, ILI9488
- Touch controller: not yet confirmed (XPT2046 is only a placeholder assumption)
- microSD SPI
- PCF8574 I/O expander (chip marking/address must be confirmed)
- Two independent analog joystick modules (4 ADC signals)
- MAX98357 I2S amplifier

## Safety: do not flash the hardware yet
All GPIO values in `include/pinmap.h` are deliberately set to `-1`. Confirm your exact board pinout and display breakout before assigning GPIOs. Some ESP32-S3 GPIOs are reserved or have board-specific constraints. The TFT dimensions/rotation may also need adjustment.

## Build
GitHub Actions builds the PlatformIO project on pushes and manual runs. To build locally:
1. Install PlatformIO.
2. Run `pio run` from the repository root.

## Current scaffold features
- PlatformIO ESP32-S3 Arduino build configuration
- Display status/diagnostic screen (once pin mapping is safely configured)
- PCF8574 and SD initialization placeholders
- Serial analog joystick readings when ADC pins are assigned

## Firmware direction: Retro-Go port
The planned emulator firmware will be based on the open-source Retro-Go project, with a custom `retrohandheld` target/overlay. The initial port scaffold and hardware profile are in `retro-go-overlay/`. Current CI checks the target profile and still builds the original hardware diagnostic scaffold; a Retro-Go firmware image is not yet produced.


## Planned work
- Confirm board, TFT and touch controller pinout
- Hardware diagnostics (screen, touch, SD, expander, joystick calibration)
- Button mapping/debounce
- MAX98357 I2S audio test
- ROM browser and storage layout
- Integrate Retro-Go-compatible emulator cores and launcher
- Save states and game-specific input mapping

## ROMs
No game ROM files are included. Use ROMs you legally own and are permitted to use.

## ROM folder suggestion
```
/roms/gb
/roms/gbc
/roms/nes
/roms/sms
/roms/gg
/roms/lynx
/roms/pce
/saves
```
