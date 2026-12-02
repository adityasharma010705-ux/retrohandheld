# RetroHandheld (ESP32-S3)

Hardware bring-up project for the planned ESP32-S3 N16R8 handheld.

## Current stage
This repository now contains a **compile-tested unified Retro-Go firmware target** plus hardware-driver scaffolding. The launcher and selected emulator cores are linked into one `retro-core` ESP32-S3 app image. It is not yet a flash-ready or hardware-tested release.

## Target hardware
- ESP32-S3 N16R8 (16 MB flash / 8 MB PSRAM; exact module/board pinout must be verified)
- 480×320 SPI TFT, ILI9488
- Touch controller: XPT2046 identified; SPI driver scaffold added, runtime disabled until wiring is confirmed
- Separate SPI microSD module (reference design with 74LVC125A level-shifter/buffer and onboard regulator; exact module VCC and board revision must be verified)
- Two PCF8574T 8-bit I²C expanders for 16 active-low buttons; VOL+/VOL− remain direct ESP32-S3 inputs. Independent bank-failure handling and host regression tests are implemented
- Two independent analog joystick modules (4 ADC signals)
- MAX98357 I2S amplifier with configurable ESP-IDF transmit adapter (not initialized)

## Safety: do not flash the hardware yet
All peripheral GPIO values in the target configuration are deliberately set to `-1`. Confirm your exact board pinout and display breakout before assigning GPIOs. Some ESP32-S3 GPIOs are reserved or have board-specific constraints. The TFT dimensions/rotation may also need adjustment.

## Build
GitHub Actions validates the PlatformIO diagnostic build, standalone ESP-IDF scaffold, host tests, and pinned Retro-Go custom target. The Retro-Go target uses ESP-IDF 5.3.2 and the pinned upstream commit in `retro-go-overlay/upstream.json`. A successful CI build proves compilation only; it does not prove the board boots or runs games.

## Current scaffold features
- PlatformIO ESP32-S3 Arduino build configuration
- RetroHandheld 480×320 display dashboard preview (once TFT SPI pin mapping is safely configured)
- Configurable ESP-IDF SDSPI/FAT mount and ROM-folder scan service added; remains inactive until actual module voltage and GPIO wiring are verified
- Configurable ESP-IDF ADC1 adapter for both joysticks (four axes); channels and calibration remain unassigned
- Dual PCF8574T I²C input driver and 16-button mapping; two direct volume inputs with edge debounce. GPIOs remain disabled pending final pin allocation

## Firmware integration: Retro-Go
The custom `retrohandheld` target integrates the upstream Retro-Go launcher and GB/GBC, NES, SMS/Game Gear, PC Engine, Game & Watch, Lynx, and SNES frontends into one `retro-core` app image. A boot dispatcher selects the launcher or emulator using Retro-Go’s saved application namespace. The single 16 MB factory app partition avoids relying on unavailable second app partitions. CI also host-tests the namespace routing and launcher registration consistency. This architecture is compile-tested, but boot-to-launcher/game switching still needs physical validation.


## First display wiring
- A cautious candidate wiring reference for the YD-ESP32-S3 N16R8 and common 3.5-inch ILI9488 SPI module is in [`docs/first-display-wiring.md`](docs/first-display-wiring.md).
- This is a proposed first-test map, not proof of the user's exact module revision or physical wiring. `include/pinmap.h` stays disabled until labels and connections are checked.

## Display dashboard stage
- `src/main.cpp` now draws a dashboard with a title bar, welcome panel, Games/System cards, and Games Library/Settings/About menu.
- This is a display-only preview: no SD, touch, matrix GPIOs, joystick, button, or audio peripherals are initialized.
- The TFT remains disabled while its SPI GPIO mapping is unset. Do not flash until `include/pinmap.h` matches the actual wiring.

## Peripheral integration notes
- [SPI microSD and ROM storage](docs/sd-card-spi-integration.md)
- [Dual PCF8574T button expanders](docs/pcf8574t-button-expander.md)
- [MAX98357 I2S audio](docs/audio-max98357.md)
- [Provisional complete GPIO allocation](docs/provisional-full-pin-map.md)
- [Hardware bring-up and release checklist](docs/hardware-bringup-checklist.md)
- [Dual joystick ADC and axis mapping](docs/joystick-adc-integration.md)

## Planned work
- Confirm board, TFT and touch controller pinout
- Hardware diagnostics (screen, touch, SD, joystick calibration)
- Validate PCF8574T wiring, I²C addresses, button mapping and debounce
- MAX98357 I2S audio test
- ROM browser and storage layout
- Confirm board, display, touch, SD and controller wiring before enabling peripheral runtime
- Validate unified Retro-Go launcher-to-game and game-to-launcher restart flow on hardware
- Verify SD ROM loading, saves, save states, and MAX98357 audio on the physical device

## ROMs
No game ROM files are included. Use ROMs you legally own and are permitted to use.

## ROM folder
Place legally obtained ROM files in the `roms/` folder at the root of the microSD card (mounted by firmware at `/sd/roms`). The catalog scans subfolders up to four levels deep and keeps their relative paths.

Supported extensions include `.gb`, `.gbc`, `.nes`, `.fc`, `.fds`, `.nsf`, `.sms`, `.sg`, `.gg`, `.lnx`, `.pce`, `.gw`, `.col`, and `.rom` (Coleco `.rom` files must be inside `roms/col/`). ZIP and `.rom` archives are identified by a system-named directory anywhere in their relative path, so nested folders work too. Examples: `roms/gb/Pokemon.zip`, `roms/gb/favorites/Pokemon.zip`, `roms/gbc/Zelda.zip`, `roms/nes/homebrew/Contra.zip`, `roms/sms/Sonic.zip`, `roms/gg/Sonic.zip`, `roms/pce/Bonk.zip`, and `roms/gw/Watch.zip`. No ROMs are bundled with this project.

### ILI9488 troubleshooting reference
See [docs/ili9488-troubleshooting.md](docs/ili9488-troubleshooting.md) for the TFT_eSPI discussion supplied as a display-debugging reference. Its FT6236 touch controller and LilyGo pin assignments do not apply to this project's XPT2046 module and ESP32-S3 N16R8 board.
