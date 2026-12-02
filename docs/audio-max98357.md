# MAX98357 I2S audio adapter

The firmware now includes a configurable ESP-IDF standard-I2S transmit adapter in `max98357_i2s_espidf.c/.h`.

- Caller supplies I2S port, BCLK, WS/LRC, DATA/DIN, sample rate, sample width, and mono/stereo mode.
- MCLK and input data pins are unused for the MAX98357 output path.
- Supported PCM widths are 16, 24, and 32 bits; 24-bit mode selects the 384× MCLK multiple.
- The adapter exposes init, blocking PCM write, and deinit functions.
- Initialize an adapter instance with `RH_MAX98357_INITIALIZER` before first use.

No GPIO defaults are assigned and `app_main` does not initialize audio. Confirm the actual amplifier breakout pin labels, power requirements, speaker impedance, and the ESP32-S3 GPIO map before enabling it. The adapter has not been tested against physical audio hardware.
