# ESP-IDF integration scaffold

This isolated ESP-IDF application is the next integration milestone, separate from the known-good PlatformIO diagnostics.

## Build
From this directory, with ESP-IDF 5.3.x installed:

```sh
idf.py set-target esp32s3
idf.py build
```

The CI job builds this scaffold in the official ESP-IDF container. This is a framework build test, **not yet Retro-Go emulator integration**.

## ILI9488 driver scaffold
The project now contains an experimental ILI9488 command/window core plus an ESP-IDF SPI adapter. The core is host-testable with a mock transport; the adapter requires explicit SPI/DC/CS GPIO values and is **not called by app_main**. Panel initialization, MADCTL/rotation, electrical settings, and SPI bus-sharing behavior have not been hardware-verified.

## Safety/port status
- Target: ESP32-S3
- Flash profile: 16 MB; actual board/module configuration must be confirmed.
- Octal PSRAM settings are profile assumptions to be verified against module documentation/hardware.
- GPIO assignments are deliberately absent.
- Display, SD, audio, touch and controls are not initialized.
- No hardware is flashed.
