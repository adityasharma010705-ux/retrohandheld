#include "joystick_mapper.h"

uint32_t rh_joystick_directions(int x_delta, int y_delta, int deadzone)
{
    if (deadzone < 0) deadzone = 0;
    uint32_t result = 0;
    if (x_delta < -deadzone) result |= RH_BUTTON_LEFT;
    else if (x_delta > deadzone) result |= RH_BUTTON_RIGHT;
    if (y_delta < -deadzone) result |= RH_BUTTON_UP;
    else if (y_delta > deadzone) result |= RH_BUTTON_DOWN;
    return result;
}

uint32_t rh_joystick_raw_directions(int raw_x, int raw_y,
                                    const rh_joystick_calibration_t *cal)
{
    if (cal == 0) return 0;
    int x_delta = raw_x - cal->x_center;
    int y_delta = raw_y - cal->y_center;
    if (cal->invert_x) x_delta = -x_delta;
    if (cal->invert_y) y_delta = -y_delta;
    return rh_joystick_directions(x_delta, y_delta, cal->deadzone);
}

uint32_t rh_dual_joystick_directions(int left_x, int left_y,
                                     int right_x, int right_y,
                                     int deadzone)
{
    const uint32_t left = rh_joystick_directions(left_x, left_y, deadzone);
    if (left) return left;
    return rh_joystick_directions(right_x, right_y, deadzone);
}
