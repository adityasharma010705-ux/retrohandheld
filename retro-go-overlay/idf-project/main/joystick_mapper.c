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
