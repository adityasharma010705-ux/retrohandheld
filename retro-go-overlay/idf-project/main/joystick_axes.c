#include "joystick_axes.h"

#include <stdlib.h>

int16_t rh_joystick_axis_normalize(int raw, int center, int deadzone, int invert)
{
    if (raw < 0) raw = 0;
    if (raw > 4095) raw = 4095;
    if (center < 0) center = 0;
    if (center > 4095) center = 4095;
    if (deadzone < 0) deadzone = 0;
    if (deadzone > 4094) deadzone = 4094;

    int delta = raw - center;
    if (invert) delta = -delta;
    const int magnitude = abs(delta);
    if (magnitude <= deadzone) return 0;

    const int positive_span = invert ? center : 4095 - center;
    const int negative_span = invert ? 4095 - center : center;
    const int span = delta > 0 ? positive_span : negative_span;
    if (span <= deadzone) return 0;

    int scaled = ((magnitude - deadzone) * 32767) / (span - deadzone);
    if (scaled > 32767) scaled = 32767;
    return (int16_t)(delta < 0 ? -scaled : scaled);
}

int rh_joystick_axes_from_raw(const int raw[4],
                              const rh_joystick_calibration_t *left_cal,
                              const rh_joystick_calibration_t *right_cal,
                              rh_joystick_axes_t *axes)
{
    if (!raw || !left_cal || !right_cal || !axes) return -1;
    axes->left_x = rh_joystick_axis_normalize(raw[0], left_cal->x_center,
                                             left_cal->deadzone, left_cal->invert_x);
    axes->left_y = rh_joystick_axis_normalize(raw[1], left_cal->y_center,
                                             left_cal->deadzone, left_cal->invert_y);
    axes->right_x = rh_joystick_axis_normalize(raw[2], right_cal->x_center,
                                               right_cal->deadzone, right_cal->invert_x);
    axes->right_y = rh_joystick_axis_normalize(raw[3], right_cal->y_center,
                                               right_cal->deadzone, right_cal->invert_y);
    return 0;
}
