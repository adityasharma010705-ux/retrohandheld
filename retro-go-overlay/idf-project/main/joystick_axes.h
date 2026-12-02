#pragma once

#include <stdint.h>
#include "joystick_mapper.h"

typedef struct {
    int16_t left_x;
    int16_t left_y;
    int16_t right_x;
    int16_t right_y;
} rh_joystick_axes_t;

/* Convert four 12-bit ADC samples into signed -32767..32767 dual-stick axes. */
int16_t rh_joystick_axis_normalize(int raw, int center, int deadzone, int invert);
int rh_joystick_axes_from_raw(const int raw[4],
                              const rh_joystick_calibration_t *left_cal,
                              const rh_joystick_calibration_t *right_cal,
                              rh_joystick_axes_t *axes);
