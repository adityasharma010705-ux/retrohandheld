# Dual joystick ADC integration

The firmware now includes an ESP-IDF oneshot ADC adapter for the four analog axes from two PS2-style joystick modules.

- Uses ADC1 only to avoid ADC2/Wi-Fi contention.
- Accepts four distinct ADC1 channel numbers from the caller.
- Configures 12-bit conversion with 12 dB attenuation.
- Reads left X/Y and right X/Y as raw 0–4095 values.
- Returns a complete four-axis sample only if all four conversions succeed.
- Initialize the adapter instance with `RH_JOYSTICK_ADC_INITIALIZER` before first use.

The ADC channel-to-GPIO mapping is board-specific. Verify the ESP32-S3 N16R8 module pinout and ensure the joystick outputs do not exceed the ADC input range before configuring channels. No ADC channels are assigned in `app_main`; calibration and dead-zone mapping remain separate stages.

The separate `joystick_axes.c/.h` module converts the four raw 12-bit samples into four signed axes in the range -32767 to +32767, with independent center, dead-zone, and inversion settings for each stick. Host tests cover center, dead-zone, endpoints, and inversion. The new `controller_runtime_scan_dual` path combines the 4x4 matrix, left-stick digital direction mapping, and all four analog axes in one sample. The axes are not yet connected to the upstream Retro-Go gamepad API.