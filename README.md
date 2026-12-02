# RetroHandheld (ESP32-S3)

Hardware bring-up project for the planned ESP32-S3 N16R8 handheld.

## Current stage
This repository begins with a **hardware test scaffold**, not a finished Retro-Go emulator build. It is designed to build in GitHub Actions and will grow into the console firmware after the exact board and wiring are confirmed.

## Target hardware
- ESP32-S3 N16R8 (16 MB flash / 8 MB PSRAM; exact module/board pinout must be verified)
- 480×320 SPI TFT, ILI9488
- Touch controller: XPT2046 identified; SPI driver scaffold added, runtime disabled until wiring is confirmed
- Separate SPI microSD module (reference design with 74LVC125A level-shifter/buffer and onboard regulator; exact module VCC and board revision must be verified)
- Direct 4×4 button matrix (no I/O expander required; one diode per switch)
- Two independent analog joystick modules (4 ADC signals)
- MAX98357 I2S amplifier with configurable ESP-IDF transmit adapter (not initialized)

## Safety: do not flash the hardware yet
All GPIO values in `include/pinmap.h` are deliberately set to `-1`. Confirm your exact board pinout and display breakout before assigning GPIOs. Some ESP32-S3 GPIOs are reserved or have board-specific constraints. The TFT dimensions/rotation may also need adjustment.

## Build
GitHub Actions builds the PlatformIO project on pushes and manual runs. To build locally:
1. Install PlatformIO.
2. Run `pio run` from the repository root.

## Current scaffold features
- PlatformIO ESP32-S3 Arduino build configuration
- RetroHandheld 480×320 display dashboard preview (once TFT SPI pin mapping is safely configured)
- Configurable ESP-IDF SDSPI/FAT mount and ROM-folder scan service added; remains inactive until actual module voltage and GPIO wiring are verified
- Configurable ESP-IDF ADC1 adapter for both joysticks (four axes); channels and calibration remain unassigned
- Direct 4×4 button matrix scanner and configurable ESP-IDF GPIO adapter (no I/O expander), logical mapper, and shared debounce/edge runtime

## Firmware direction: Retro-Go port
The planned emulator firmware will be based on the open-source Retro-Go project, with a custom `retrohandheld` target/overlay. The initial port scaffold and hardware profile are in `retro-go-overlay/`. Current CI checks the target profile and still builds the original hardware diagnostic scaffold; a Retro-Go firmware image is not yet produced.


## First display wiring
- A cautious candidate wiring reference for the YD-ESP32-S3 N16R8 and common 3.5-inch ILI9488 SPI module is in [`docs/first-display-wiring.md`](docs/first-display-wiring.md).
- This is a proposed first-test map, not proof of the user's exact module revision or physical wiring. `include/pinmap.h` stays disabled until labels and connections are checked.

## Display dashboard stage
- `src/main.cpp` now draws a dashboard with a title bar, welcome panel, Games/System cards, and Games Library/Settings/About menu.
- This is a display-only preview: no SD, touch, matrix GPIOs, joystick, button, or audio peripherals are initialized.
- The TFT remains disabled while its SPI GPIO mapping is unset. Do not flash until `include/pinmap.h` matches the actual wiring.

## Peripheral integration notes
- [SPI microSD and ROM storage](docs/sd-card-spi-integration.md)
- [Direct 4×4 button matrix](docs/button-matrix-integration.md)
- [MAX98357 I2S audio](docs/audio-max98357.md)
- [Dual joystick ADC and axis mapping](docs/joystick-adc-integration.md)

## Planned work
- Confirm board, TFT and touch controller pinout
- Hardware diagnostics (screen, touch, SD, joystick calibration)
- Button mapping/debounce
- MAX98357 I2S audio test
- ROM browser and storage layout
- Integrate Retro-Go-compatible emulator cores and launcher
- Save states and game-specific input mapping

## ROMs
No game ROM files are included. Use ROMs you legally own and are permitted to use.

## ROM folder
Place legally obtained ROM files in the `roms/` folder at the root of the microSD card (mounted by firmware at `/sd/roms`). The catalog scans subfolders up to four levels deep and keeps their relative paths.

Supported extensions include `.gb`, `.gbc`, `.nes`, `.fc`, `.fds`, `.nsf`, `.sms`, `.sg`, `.gg`, `.lnx`, `.pce`, `.gw`, `.col`, and `.rom` (Coleco `.rom` files must be inside `roms/col/`). ZIP archives are detected in system-named folders, for example `roms/gb/Pokemon.zip`, `roms/gbc/Zelda.zip`, `roms/nes/Contra.zip`, `roms/sms/Sonic.zip`, `roms/gg/Sonic.zip`, `roms/pce/Bonk.zip`, and `roms/gw/Watch.zip`. No ROMs are bundled with this project.

### ILI9488 troubleshooting reference
See [docs/ili9488-troubleshooting.md](docs/ili9488-troubleshooting.md) for the TFT_eSPI discussion supplied as a display-debugging reference. Its FT6236 touch controller and LilyGo pin assignments do not apply to this project's XPT2046 module and ESP32-S3 N16R8 board.
