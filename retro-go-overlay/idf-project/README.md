# ESP-IDF RetroHandheld target scaffold

This project keeps the PlatformIO diagnostic build separate from the Retro-Go ESP-IDF port.

## Build
With ESP-IDF 5.3.x installed:

```sh
idf.py set-target esp32s3
idf.py build
```

The standalone CI job builds this application without cloning upstream. A second CI job fetches the exact Retro-Go revision recorded in `../upstream.json`, applies the local target overlay, and builds `RG_TARGET_RETROHANDHELD`.

## Custom target
- Target profile: `retro-go-overlay/target/retrohandheld/config.h`
- Display callback bridge: `retro-go-overlay/drivers/display/retrohandheld_ili9488.h`
- Overlay script: `scripts/apply_retrohandheld_retro_go_target.py`
- Display: ILI9488 SPI, 480x320, RGB666 transfer path from Retro-Go's RGB565 line buffer; complete upstream display callback table is wired; physical init stays gated
- Storage: firmware builds delegate SD/SPI mounting to Retro-Go native `rg_storage_init()` on the configured candidate SPI3 host; the local SDSPI mount is reserved for the standalone scaffold to prevent double mounting
- Audio: external I2S DAC compile path enabled for MAX98357
- Input: target-specific hook connects the direct 4×4 matrix and dual-stick ADC adapter to Retro-Go’s 14-key polling API; physical polling remains gated off until GPIOs, ADC channels, and stick calibration are verified
- Touch: XPT2046 identified; shared-SPI attach/detach scaffold exists, but runtime remains disabled pending verified GPIOs and calibration

## Safety gate
`RH_HARDWARE_WIRING_CONFIRMED=0` and every display, SD and I2S GPIO macro is -1. The target compiles the callback/driver code but does not initialize the physical peripherals. `app_main` remains a diagnostic entry point and does not launch Retro-Go. CI artifacts are compile-only and **must not be treated as flash-ready firmware**. No hardware is flashed.
