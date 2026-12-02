#include <assert.h>
#include <stdint.h>
#include "joystick_axes.h"

int main(void)
{
    assert(rh_joystick_axis_normalize(2048, 2048, 120, 0) == 0);
    assert(rh_joystick_axis_normalize(2100, 2048, 120, 0) == 0);
    assert(rh_joystick_axis_normalize(4095, 2048, 120, 0) == 32767);
    assert(rh_joystick_axis_normalize(0, 2048, 120, 0) == -32767);
    assert(rh_joystick_axis_normalize(0, 2048, 120, 1) == 32767);
    assert(rh_joystick_axis_normalize(4095, 2048, 120, 1) == -32767);

    const int raw[4] = {4095, 0, 0, 4095};
    const rh_joystick_calibration_t left = {2048, 2048, 120, 0, 0};
    const rh_joystick_calibration_t right = {2048, 2048, 120, 1, 1};
    rh_joystick_axes_t axes = {0};
    assert(rh_joystick_axes_from_raw(raw, &left, &right, &axes) == 0);
    assert(axes.left_x == 32767 && axes.left_y == -32767);
    assert(axes.right_x == 32767 && axes.right_y == -32767);
    assert(rh_joystick_axes_from_raw(NULL, &left, &right, &axes) == -1);
    return 0;
}
