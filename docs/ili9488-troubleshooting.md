# ILI9488 troubleshooting reference

Reference supplied by the project owner:
https://github.com/Bodmer/TFT_eSPI/discussions/3264

This is a TFT_eSPI discussion about an ESP32-S3 and 3.5-inch ILI9488 display. It is useful as a troubleshooting reference, not a drop-in driver or proof that its board configuration matches this ESP32-S3 N16R8 + red SPI TFT module.

## Important differences

- The discussion's touch controller is FT6236 (capacitive/I2C); this project has identified its touch controller as XPT2046 (resistive/SPI). Do not copy its touch library or touch wiring.
- The discussion considers SPI versus 8-bit parallel. This project's module is being treated as SPI; do not switch to parallel without confirming the actual module interface.
- Its example uses a different LilyGo ESP32-S3 board. Do not copy its GPIO assignments.

## Display troubleshooting checklist

1. Confirm the panel controller marking and the module's actual SPI pin labels.
2. Confirm SPI mode, clock rate, chip-select and D/C timing. Start at a conservative SPI clock and increase only after stable operation.
3. Confirm 480x320 geometry, rotation/MADCTL and address-window bounds.
4. If red/blue/green colours are wrong or colours appear inverted, test MADCTL colour order and the ILI9488 display-inversion command (INVON 0x21 / INVOFF 0x20) as controlled alternatives. Do not enable inversion by default; the correct setting is panel-specific.
5. For SPI ILI9488, verify the pixel transfer format and byte order. The current driver sends RGB666 (three bytes per pixel) for serial SPI.
6. If graphics corrupt when other peripherals run, inspect SPI bus sharing, chip-select isolation, DMA buffer alignment/size, power stability, grounding and wiring length. Reduce SPI clock while diagnosing.
7. If the image is unstable when cables are touched, check supply voltage, ground return, connector contact and signal integrity before changing software.
8. Check backlight separately from display data; brightness issues are not necessarily an ILI9488 command issue.

## Project-specific safety state

- The discussion is a reference only; no code or GPIO map is copied from the LilyGo setup.
- The discussion's FT6236 touch driver is not applicable to this project's XPT2046.
- No hardware pin assignments are enabled by this document.
- Do not claim display compatibility or mark the display validated until this exact module has been tested on the target ESP32-S3 N16R8 board.


## ESP32-S3 TFT_eSPI configuration — Discussion #3752

Reference:
https://github.com/Bodmer/TFT_eSPI/discussions/3752

The discussion reports an ESP32-S3 + ILI9488 TFT_eSPI crash that was resolved for one user by adding `#define USE_HSPI_PORT`. A later reply reports a working TFT_eSPI 2.5.43 configuration with MOSI GPIO11 and SCK GPIO12. Another reply explains that SPI peripherals share SCK/MOSI/MISO and use separate CS lines.

This repository's PlatformIO Arduino dashboard uses TFT_eSPI, so its PlatformIO build flags now enable `USE_HSPI_PORT`. This is a software configuration choice for that TFT_eSPI path only; it does not assign GPIOs, prove physical wiring, or alter the separate ESP-IDF ILI9488 driver. The discussion's sample CS/DC/RESET/backlight pins are not copied because they belong to a different board setup.

Keep the actual pin map disabled until the exact ESP32-S3 carrier and display wiring are confirmed. If the TFT_eSPI path still fails on hardware, capture the serial boot log and verify the installed TFT_eSPI version and selected SPI host before changing pins.

## ILI9488 shared-MISO warning — Discussion #2309

Reference:
https://github.com/Bodmer/TFT_eSPI/discussions/2309

The discussion's TFT_eSPI setup explicitly warns: do not connect the ILI9488 TFT SDO pin to the shared SPI MISO line when other devices share the bus, because that display SDO output may not tri-state when TFT CS is inactive. This can cause bus contention with an SD card or touch controller.

Project wiring rule:
- Share SCK and MOSI only after confirming the module pin labels and electrical compatibility.
- The separate microSD module's MISO output and the XPT2046 T_DO output may share the ESP32 MISO input if each device's CS correctly isolates its output.
- Do not connect the TFT controller's SDO/TFT_MISO output to that shared MISO net. Leave the TFT SDO pin disconnected unless a verified module schematic proves it is isolated or tri-stated.
- Keep independent TFT_CS, SD_CS and TOUCH_CS signals. Never tie chip-select pins together.
- The red TFT PCB also has labels for its onboard SD interface; those are not proof that the TFT controller SDO can safely share MISO. The onboard SD socket remains unused in this project's selected separate-SD-module plan.

The discussion also recommends running TFT_eSPI's `Read_User_Setup` example and checking its serial output to verify the compiler is using the intended setup. It describes one user's display that ultimately appeared faulty/possibly misidentified; therefore, try configuration and wiring checks before assuming this project's panel is defective. Do not copy the discussion's ESP32 DevKit GPIO numbers to the ESP32-S3 N16R8.

No hardware GPIO assignments are enabled by this note. Verify the actual module pin labels and continuity before wiring or powering the board.
