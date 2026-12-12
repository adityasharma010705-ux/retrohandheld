# MAX98357A I2S audio integration

## Active game-audio path

The production candidate uses Retro-Go's own audio API and its pinned upstream I2S driver. This is the path used by emulator audio submissions; the standalone adapter in `max98357_i2s_espidf.c/.h` is retained for diagnostics and is not the game playback path.

The Retro-Go target configuration selects external I2S audio:

- `RG_AUDIO_USE_EXT_DAC=1`
- `RG_AUDIO_USE_INT_DAC=0`
- I2S bit clock / BCLK: GPIO16 (`RG_GPIO_SND_I2S_BCK`)
- Word select / WS / LRC: GPIO17 (`RG_GPIO_SND_I2S_WS`)
- Serial data out / DIN on MAX98357A: GPIO18 (`RG_GPIO_SND_I2S_DATA`)
- Retro-Go's upstream I2S driver uses I2S0, 16-bit stereo frames, and applies the saved 0–100% software volume before submitting PCM to I2S.

The upstream component's CMake source directories include `drivers/audio`, where the selected `i2s.c` driver is compiled. Retro-Go exposes `rg_audio_get_volume()`, `rg_audio_set_volume(percent)`, and mute controls through its audio subsystem.

## Controls

The physical controls are assigned to gameplay and navigation, not dedicated volume buttons:

- PCF8574T 0x20: P0–P3 D-pad; P4–P7 A/B/X/Y.
- PCF8574T 0x21: P0–P3 L1/L2/R1/R2; P4 Start; P5 Select; P6 Back; P7 Quick Menu.
- Joystick click switches remain separate L3/R3 USB gamepad controls.

There are no dedicated physical volume-up/down buttons in the current layout. Volume should be controlled through the console's software settings/menu when that UI is integrated; do not rely on the legacy direct-GPIO volume-button path.

## Separate diagnostic adapter

The repository also contains a configurable ESP-IDF MAX98357A adapter in `max98357_i2s_espidf.c/.h`. It supports caller-selected I2S port, pins, sample rate and PCM width, plus software gain. It is not initialized by `app_main` and is not the active Retro-Go game-audio path.

## Hardware status and checks

- GPIO16/17/18 are candidate assignments from the current wiring map, not physically verified connections.
- Keep `RH_HARDWARE_WIRING_CONFIRMED=0` until the amplifier board labels, supply voltage, common ground, speaker impedance, and wiring have been checked.
- Connect the speaker only between MAX98357A `SPK+` and `SPK-`; neither output is a ground terminal.
- CI can prove compilation and host-side adapter tests, but cannot prove audible output, noise level, clipping, thermal behavior, or correct speaker wiring.
- No physical speaker playback test has been completed.
