# TFT_eSPI Discussion #3264 — display troubleshooting reference

Reference: https://github.com/Bodmer/TFT_eSPI/discussions/3264

This is a discussion, not a complete drop-in firmware project. It describes an ESP32-S3 with an ILI9488 display and **FT6236 capacitive** touch controller, and mentions TFT_eSPI plus Adafruit_FT6206. Our target display is ILI9488 over SPI and our identified touch controller is **XPT2046 resistive**, so the touch library and wiring in that discussion must not be copied.

## Useful display lessons

- The author reports that their ILI9488 panel showed inverted colors and that `tft.invertDisplay(true)` corrected the colors on their particular setup.
- The discussion highlights checking width, height, rotation and board-specific pin definitions.
- The author reports display corruption when adding other functionality; this is a symptom to investigate with SPI wiring, signal integrity, transfer size, task ownership and DMA/buffer behavior. The discussion does not establish a universal fix.
- SPI+DMA versus parallel is discussed as an open experiment, not a proven recommendation for our board.

## How this project will use the reference

1. Keep the current ESP-IDF ILI9488 SPI driver as the primary integration path; TFT_eSPI is an Arduino library and is not a drop-in replacement for this ESP-IDF Retro-Go overlay.
2. The ILI9488 core now exposes `rh_ili9488_set_inversion(display, true/false)`, sending ILI9488 INVON (0x21) / INVOFF (0x20). The default remains unchanged until the physical panel is tested.
3. During hardware bring-up, test normal and inverted color modes using solid red, green, blue, white and black screens.
4. Verify 480x320 dimensions, rotation/MADCTL, RGB666 SPI pixel transfer and actual module wiring independently.
5. Keep XPT2046 driver and calibration separate; do not substitute FT6236/FT6206 capacitive-touch code.

## Limits

Discussion #3264 has no replies and describes a different board/display-touch combination. Its observations are troubleshooting clues only. It does not prove our exact ILI9488 module's inversion setting, pinout, performance or compatibility. No hardware has been tested as a result of this reference.
