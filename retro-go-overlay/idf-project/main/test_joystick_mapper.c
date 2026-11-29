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
    assert(rh_joystick_directions(100, 100, 100) == 0); /* threshold is inclusive */
    assert(rh_joystick_directions(100, 100, -1) == (RH_BUTTON_RIGHT | RH_BUTTON_DOWN));
    return 0;
}
