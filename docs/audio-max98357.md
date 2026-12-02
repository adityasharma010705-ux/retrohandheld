# MAX98357 I2S audio adapter

The firmware includes a configurable ESP-IDF standard-I2S transmit adapter in `max98357_i2s_espidf.c/.h`.

- Caller supplies I2S port, BCLK, WS/LRC, DATA/DIN, sample rate, sample width, and mono/stereo mode.
- MCLK and input data pins are unused for the MAX98357 output path.
- Supported PCM widths are 16, 24, and 32 bits; 24-bit mode selects the 384× MCLK multiple.
- The adapter exposes init, blocking PCM write, deinit, and 0–100% software volume APIs.
- Volume starts at 100%; `rh_max98357_set_volume()` sets an absolute level, and `rh_max98357_adjust_volume()` changes it by a signed percentage.
- Pass newly pressed logical button edges to `rh_max98357_handle_volume_buttons()`: VOL+ raises volume by 5 percentage points and VOL− lowers it by 5 points. Simultaneous presses cancel each other.
- Software gain is applied to signed 16-bit or 32-bit PCM samples before I2S transmission. 24-bit samples are passed unchanged at 100%; non-100% gain returns `ESP_ERR_NOT_SUPPORTED` because 24-bit packing differs between producers.
- Initialize instances with `RH_MAX98357_INITIALIZER` before first use.

The volume handler is an audio-layer API; the application must call it with newly-pressed button edges while the audio instance is active. The raw button adapter already exposes the two dedicated volume bits. No GPIO defaults are assigned and `app_main` does not initialize audio. Confirm the amplifier breakout pin labels, power requirements, speaker impedance, PCM format, and ESP32-S3 GPIO map before enabling it. This adapter has not been tested on physical hardware.
