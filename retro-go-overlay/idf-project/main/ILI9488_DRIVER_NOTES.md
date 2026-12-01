# ILI9488 SPI driver scaffold notes

This is an **experimental software scaffold**, not a hardware-tested driver.

## Files
- `ili9488_spi.c/.h`: transport-independent command/window core, RGB565.
- `ili9488_spi_espidf.c/.h`: configurable ESP-IDF SPI adapter with DC, optional reset, DMA buffer and pixel byte-order conversion.
- `test_ili9488_spi.c`: host mock tests for command order, bounds, window encoding, pixel-count enforcement and error propagation.

## Current behavior
- Initialization uses software reset (0x01), sleep-out (0x11), RGB565 pixel format (0x3A/0x55), caller-provided MADCTL (0x36), and display-on (0x29).
- Window helper sends column (0x2A), row (0x2B), and RAM write (0x2C) commands. Pixel writes require the exact selected-window pixel count.
- The ESP-IDF adapter expects MOSI, SCLK, CS and DC GPIOs plus a valid SPI host; MISO and reset may be set to -1 when absent. All pin values must be verified. It currently initializes its own SPI bus, so sharing that host with the SD driver is not yet handled.

## Unverified panel details
The exact ILI9488 breakout, logic voltage, reset/backlight circuit, RGB/BGR ordering, MADCTL/rotation, panel offsets, init/gamma tuning and maximum SPI clock are unknown. The minimal init sequence may be insufficient. The driver is not called from `app_main`; GPIOs remain unset and touch remains disabled.
