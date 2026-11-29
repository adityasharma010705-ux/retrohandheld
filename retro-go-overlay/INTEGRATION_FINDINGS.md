# Retro-Go integration findings (pinned upstream)

Reviewed at upstream commit `4ced120669750ca7228fd0414211430c1d923166`.

## Confirmed source architecture
- Retro-Go is an ESP-IDF component with CMake component registration (`components/retro-go/CMakeLists.txt`).
- Its display API is a driver interface (`rg_display_driver_t`) with init/deinit/sync/backlight/window/buffer/send-buffer callbacks.
- The pinned ESP32-S3 devkit target is 320x240 and uses an ILI9341/ST7789 display path. It is not a drop-in target for this project's assumed SPI ILI9488 480x320 display.
- Upstream I2S audio driver uses ESP-IDF I2S APIs. The target profile currently marks external DAC enabled in its example target, but this project must not copy those settings or pin assignments until the MAX98357 wiring is confirmed.
- Upstream target SDK config includes 16MB flash and octal PSRAM options, but board-level flash/PSRAM modes and timings must be verified against the actual module.

## Port decisions
1. Keep the diagnostic PlatformIO build as a separate, known-good CI check.
2. Build an ESP-IDF integration target in a separate directory so it cannot silently replace the diagnostic artifact.
3. Implement an ILI9488 SPI driver behind Retro-Go's display callbacks. Do not reuse parallel/I80 ILI9488 drivers. Driver initialization sequence, SPI pins, DC/reset/backlight and DMA behavior remain unverified.
4. Keep GPIO values unset and touch disabled. No automatic flashing.
5. Enable the MAX98357 driver only after I2S BCLK/LRCLK/DIN and amplifier power/enable wiring are confirmed.
6. SD SPI host/bus sharing and PCF8574 address/interrupt/polarity are unresolved and must be tested/documented before enabling.

## Current gate
CI success only verifies the diagnostic scaffold and source-pin/license checks. It does not compile Retro-Go or prove hardware compatibility. The next implementation milestone is an isolated ESP-IDF target scaffold and compile-only integration, before adapting the display/input/audio drivers.
