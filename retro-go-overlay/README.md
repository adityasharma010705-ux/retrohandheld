# Retro-Go RetroHandheld target overlay

This is the first integration layer for adapting upstream [Retro-Go](https://github.com/ducalex/retro-go) to this handheld. The upstream ESP32-S3 target is **not** copied as-is: its fixed GPIOs and 320x240 ILI9341/ST7789 display assumptions do not match this hardware.

## Hardware profile
- ESP32-S3 N16R8: 16 MB flash, 8 MB PSRAM
- SPI TFT: ILI9488, 480x320 (interface and exact breakout still need confirmation)
- microSD storage (SPI)
- Touch: XPT2046 resistive controller identified; SPI driver and launcher-selection scaffold exist, but runtime stays disabled pending verified GPIOs and calibration
- Two independent analog sticks (four ADC axes)
- Direct 4×4 button matrix with a logical 16-button map; no I/O expander is required
- MAX98357 I2S audio

## Porting phases
1. Keep the existing safe PlatformIO hardware-check build.
2. Pin upstream source revision/license (recorded in `upstream.json`); CI fetches and compile-checks it, but it is not vendored into the launcher.
3. Create a Retro-Go custom target/config with **all GPIOs unset** until wiring is verified.
4. Add a host-tested ILI9488 command/window core and configurable ESP-IDF SPI transport scaffold. The Retro-Go display-driver bridge now supplies the full upstream callback table (init/deinit/sync/backlight/window/buffer/send), and the overlay selects it for RG_SCREEN_DRIVER=2.
5. Compile the callback bridge in the pinned upstream target; verify panel init/orientation only after the exact breakout and wiring are confirmed.
6. Implement button/joystick mapping and PCF8574 scan, with ADC calibration.
7. Enable MAX98357 I2S output and SD mounting, including shared-SPI coordination.
8. Current checkpoint: the pinned custom target compiles in CI with GPIOs disabled. Next integrate the real top-level `launcher/` component, `retro-core/main` dispatch and selected emulator components; the current target does not yet link these into a playable application.
9. Adapt the local controller, SD/FAT and MAX98357 adapters to Retro-Go's input, storage and audio lifecycle.
10. Hardware bring-up and testing only after user confirms wiring; no automatic flashing.

## Important
The overlay is a porting scaffold, not a working Retro-Go image. `upstream.json` pins a specific upstream commit for reproducible review; source is not yet vendored. CI currently compiles the original diagnostic scaffold and validates this profile. The build cannot establish display/touch/input compatibility without hardware information.


## Latest validation
- GitHub Actions workflow run #340 passed on 2026-12-02 (commit `f324dd4a77638b8d146adb1d1663eb8eb9e725f4`). All 25 host-test steps, the ESP-IDF scaffold build, and the pinned Retro-Go custom-target compile succeeded.
- CI artifacts are diagnostic/compile-only outputs. They are not a verified playable or flash-ready firmware image.
- Hardware GPIOs remain unassigned and runtime initialization remains disabled. Do not flash this build expecting the display, touch, SD card, controls, audio or games to work.
