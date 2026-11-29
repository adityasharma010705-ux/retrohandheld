#pragma once
#include <stdint.h>
#include "input_mapper.h"

/* Converts signed joystick offsets from calibrated center into directional bits.
 * deadzone is an absolute threshold in the same units as x_delta/y_delta.
 * Positive Y means down (common ADC orientation); callers may invert if wired differently. */
uint32_t rh_joystick_directions(int x_delta, int y_delta, int deadzone);
