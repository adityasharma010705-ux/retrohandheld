# ESP-IDF integration scaffold

This isolated ESP-IDF application is the next integration milestone, separate from the known-good PlatformIO diagnostics.

## Build
From this directory, with ESP-IDF 5.3.x installed:

```sh
idf.py set-target esp32s3
idf.py build
```

The CI job builds this scaffold in the official ESP-IDF container. This is a framework build test, **not yet Retro-Go emulator integration**.

## Safety/port status
- Target: ESP32-S3
- Flash profile: 16 MB; actual board/module configuration must be confirmed.
- Octal PSRAM settings are profile assumptions to be verified against module documentation/hardware.
- GPIO assignments are deliberately absent.
- Display, SD, audio, touch and controls are not initialized.
- No hardware is flashed.
