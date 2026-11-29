# Retro-Go RetroHandheld target overlay

This is the first integration layer for adapting upstream [Retro-Go](https://github.com/ducalex/retro-go) to this handheld. The upstream ESP32-S3 target is **not** copied as-is: its fixed GPIOs and 320x240 ILI9341/ST7789 display assumptions do not match this hardware.

## Hardware profile
- ESP32-S3 N16R8: 16 MB flash, 8 MB PSRAM
- SPI TFT: ILI9488, 480x320 (interface and exact breakout still need confirmation)
- microSD storage (SPI)
- Touch: controller unknown; driver remains disabled until identified
- Two analog sticks (four ADC axes)
- Main A/B/X/Y buttons; 4-way navigation; L1/R1, L2/R2 and volume +/- buttons
- MAX98357 I2S audio
- PCF8574 expander (chip/address not yet verified)

## Porting phases
1. Keep the existing safe PlatformIO hardware-check build.
2. Pin upstream source revision/license (recorded in `upstream.json`); integrate sources only after target build-system decisions are validated.
3. Create a Retro-Go custom target/config with **all GPIOs unset** until wiring is verified.
4. Adapt the display driver for SPI ILI9488 and 480x320; don't reuse an I80/parallel ILI9488 port.
5. Implement button/joystick mapping and PCF8574 scan, with ADC calibration.
6. Enable MAX98357 I2S output and SD mounting.
7. Integrate launcher and supported cores, then produce CI artifacts.
8. Hardware bring-up and testing only after user confirms wiring; no automatic flashing.

## Important
The overlay is a porting scaffold, not a working Retro-Go image. `upstream.json` pins a specific upstream commit for reproducible review; source is not yet vendored. CI currently compiles the original diagnostic scaffold and validates this profile. The build cannot establish display/touch/input compatibility without hardware information.
