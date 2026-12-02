# Dual joystick ADC integration

The firmware now includes an ESP-IDF oneshot ADC adapter for the four analog axes from two PS2-style joystick modules.

- Uses ADC1 only to avoid ADC2/Wi-Fi contention.
- Accepts four distinct ADC1 channel numbers from the caller.
- Configures 12-bit conversion with 12 dB attenuation.
- Reads left X/Y and right X/Y as raw 0–4095 values.
- Returns a complete four-axis sample only if all four conversions succeed.
- Initialize the adapter instance with `RH_JOYSTICK_ADC_INITIALIZER` before first use.

The ADC channel-to-GPIO mapping is board-specific. Verify the ESP32-S3 N16R8 module pinout and ensure the joystick outputs do not exceed the ADC input range before configuring channels. No ADC channels are assigned in `app_main`; calibration and dead-zone mapping remain separate stages.

The separate `joystick_axes.c/.h` module converts the four raw 12-bit samples into four signed axes in the range -32767 to +32767. Its API accepts separate calibration structures for the left and right sticks, and host tests cover center, dead-zone, endpoints, and inversion. However, the current ESP-IDF input adapter still initializes both sticks from the same target macros (`RH_JOYSTICK_CENTER_X/Y`, dead-zone, and inversion), so per-stick calibration is not yet exposed in the target configuration.

The current Retro-Go `rg_input` interface consumes a 14-key bitmask, not analog axis values. The target adapter therefore converts stick movement into digital D-pad directions using `rh_dual_joystick_directions()` (left-stick priority when both sticks are moved) and maps those directions into the Retro-Go key mask. The normalized four-axis values are not passed through as analog gamepad axes. `controller_runtime_scan_dual()` is a separate portable pipeline/test path and should not be mistaken for proof of analog-axis delivery to emulator cores.

Next software step: add configurable, independently calibrated left/right stick settings and tests for the target adapter's direction-selection behavior. True analog-axis support would require extending or replacing the upstream input API and updating each supported emulator frontend; it is not currently implemented.

## Independent per-stick calibration

The target profile now exposes separate left/right X and Y center values,
dead-zones, and axis inversion flags:
`RH_JOYSTICK_L_*` and `RH_JOYSTICK_R_*`. These are compile-time starting
values only (currently 2048 center, 600 raw-count dead-zone, no inversion);
they are not measured calibration results. The digital direction threshold
is separately named `RH_JOYSTICK_DIGITAL_THRESHOLD` and is applied after
normalization. Calibrate each stick independently after the GPIO/ADC map and
hardware are verified. Do not set `RH_HARDWARE_WIRING_CONFIRMED` merely to
test these defaults.
