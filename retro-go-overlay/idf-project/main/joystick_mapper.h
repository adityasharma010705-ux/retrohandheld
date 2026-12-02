#pragma once
#include <stdint.h>
#include "input_mapper.h"

/* Converts signed joystick offsets from calibrated center into directional bits.
 * deadzone is an absolute threshold in the same units as x_delta/y_delta.
 * Positive Y means down (common ADC orientation); callers may invert if wired differently. */
uint32_t rh_joystick_directions(int x_delta, int y_delta, int deadzone);

/* Calibration/configuration for raw ADC readings. */
typedef struct {
    int x_center;
    int y_center;
    int deadzone;
    int invert_x;
    int invert_y;
} rh_joystick_calibration_t;

/* Map raw ADC values through centers, axis inversion and deadzone.
 * The calibration must be initialized with centers measured from the hardware.
 * This pure function does not read ADC or assume a particular ESP GPIO. */
uint32_t rh_joystick_raw_directions(int raw_x, int raw_y,
                                    const rh_joystick_calibration_t *cal);

/* Prefer the left stick; use the right stick as a secondary D-pad when the
 * left stick is neutral. Retro-Go's input API exposes digital keys only.
 */
uint32_t rh_dual_joystick_directions(int left_x, int left_y,
                                     int right_x, int right_y,
                                     int deadzone);
