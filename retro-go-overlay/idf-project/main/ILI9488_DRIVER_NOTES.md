# ILI9488 SPI driver scaffold notes

This is an **experimental software scaffold**, not a hardware-tested driver.

## Files
- `ili9488_spi.c/.h`: transport-independent command/window core and RGB565-to-RGB666 conversion.
- `ili9488_spi_espidf.c/.h`: configurable ESP-IDF SPI adapter with DC, optional reset, DMA buffer and pixel conversion.
- `retrohandheld_ili9488.h`: Retro-Go display-callback bridge for the custom target; hardware initialization is guarded by `RH_HARDWARE_WIRING_CONFIRMED` (0 by default).
- `test_ili9488_spi.c`: host mock tests for command order, bounds, window encoding, pixel-count enforcement, RGB conversion and error propagation.

## Current software behavior
- The ILI9488 serial-SPI path selects 18-bit RGB666 using COLMOD `0x3A/0x66`. Retro-Go's display pipeline supplies RGB565 pixels in high-byte-first order; the adapter expands each pixel to three RGB666 bytes before transmission.
- The protocol core sends software reset (0x01), sleep-out (0x11), caller-provided MADCTL (0x36), display-on (0x29), address windows (0x2A/0x2B) and RAM-write (0x2C).
- The callback bridge implements Retro-Go's line-buffer, window, synchronous-send and backlight hooks. The compile-only custom target leaves the panel disabled because the wiring-confirmation flag is 0.
- The adapter owns its SPI bus in this first version. The candidate target profile separates display and SD onto SPI2/SPI3 hosts, but no GPIOs are assigned and this host split is not hardware-verified.

## Unverified panel and board details
The exact ILI9488 breakout/interface straps, logic voltage, reset/backlight circuit, RGB/BGR ordering, MADCTL/rotation, panel offsets, init/gamma tuning, SPI clock and shared-bus behavior are unknown. The minimal init sequence may be insufficient. Touch remains disabled until its controller is identified. The driver is not enabled by the diagnostic `app_main`; no hardware is flashed.
