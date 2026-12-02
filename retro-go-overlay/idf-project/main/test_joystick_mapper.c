#include <assert.h>
#include "joystick_mapper.h"

int main(void)
{
    assert(rh_joystick_directions(0, 0, 100) == 0);
    assert(rh_joystick_directions(-101, 0, 100) == RH_BUTTON_LEFT);
    assert(rh_joystick_directions(101, 0, 100) == RH_BUTTON_RIGHT);
    assert(rh_joystick_directions(0, -101, 100) == RH_BUTTON_UP);
    assert(rh_joystick_directions(0, 101, 100) == RH_BUTTON_DOWN);
    assert(rh_joystick_directions(-50, 50, 100) == 0);
    assert(rh_joystick_directions(-150, 150, 100) == (RH_BUTTON_LEFT | RH_BUTTON_DOWN));
    assert(rh_joystick_directions(100, 100, 100) == 0); /* deadzone boundary */
    assert(rh_joystick_directions(100, 100, -1) == (RH_BUTTON_RIGHT | RH_BUTTON_DOWN));
    assert(rh_dual_joystick_directions(0, 0, -150, 0, 100) == RH_BUTTON_LEFT);
    assert(rh_dual_joystick_directions(150, 0, -150, 0, 100) == RH_BUTTON_RIGHT);
    assert(rh_dual_joystick_directions(0, 0, 0, 150, 100) == RH_BUTTON_DOWN);

    const rh_joystick_calibration_t standard = {2048, 2048, 120, 0, 0};
    assert(rh_joystick_raw_directions(2048, 2048, &standard) == 0);
    assert(rh_joystick_raw_directions(2200, 2048, &standard) == RH_BUTTON_RIGHT);
    assert(rh_joystick_raw_directions(2048, 1800, &standard) == RH_BUTTON_UP);
    const rh_joystick_calibration_t inverted = {2048, 2048, 120, 1, 1};
    assert(rh_joystick_raw_directions(2200, 1800, &inverted) == (RH_BUTTON_LEFT | RH_BUTTON_DOWN));
    assert(rh_joystick_raw_directions(2048, 2048, 0) == 0); /* null config */
    return 0;
}
