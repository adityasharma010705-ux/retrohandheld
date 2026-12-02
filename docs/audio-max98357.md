# MAX98357 I2S audio integration

The active Retro-Go target selects its upstream external-I2S audio driver (RG_AUDIO_USE_EXT_DAC=1, RG_AUDIO_USE_INT_DAC=0). The pinned driver configures I2S0 for 16-bit stereo output and reads the target's BCLK, WS/LRC, and DATA/DIN GPIO macros. The MAX98357A is an I2S DAC/amplifier and is used on this external-I2S path.

- Target macros: RG_GPIO_SND_I2S_BCK, RG_GPIO_SND_I2S_WS, and RG_GPIO_SND_I2S_DATA. They intentionally remain -1 until the complete ESP32-S3 wiring map is verified.
- Retro-Go exposes rg_audio_get_volume() and rg_audio_set_volume(percent). Its I2S driver applies the saved 0–100% gain to signed 16-bit stereo frames before sending them to the MAX98357A.
- The dedicated VOL+ and VOL− controls are read as direct active-low GPIO buttons. The input adapter debounces each transition over three 10 ms polls and changes the Retro-Go volume by 5 percentage points per new press. The setting is persisted through Retro-Go's settings store. Simultaneous volume-up and volume-down presses cancel.
- L1/L2, R1/R2, L3/R3 remain independent physical switches. L1/L2 map to Retro-Go's left shoulder key; R1/R2 map to its right shoulder key; L3 maps MENU and R3 maps OPTION.

The repository also retains a standalone configurable ESP-IDF MAX98357A I2S adapter in max98357_i2s_espidf.c/.h for non-Retro-Go diagnostics and future alternate audio paths. It supports caller-selected I2S port, pins, sample rate and PCM width, plus software gain. That adapter is not the active Retro-Go playback path and is not initialized by app_main.

No GPIO defaults are assigned and RH_HARDWARE_WIRING_CONFIRMED remains zero. Confirm the amplifier breakout pin labels, supply requirements, speaker impedance, and ESP32-S3 GPIO map before enabling audio. CI compile success does not verify speaker output; no physical hardware has been tested.
