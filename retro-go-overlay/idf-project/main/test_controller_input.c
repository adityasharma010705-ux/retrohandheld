#include <assert.h>
#include "controller_input.h"
#include "input_mapper.h"

int main(void)
{
    const uint32_t a = RH_BUTTON_A;
    const uint32_t b = RH_BUTTON_B;
    const uint32_t mask = a | b;
    const rh_joystick_calibration_t cal = {
        .x_center = 2048, .y_center = 2048, .deadzone = 300,
        .invert_x = 0, .invert_y = 0
    };

    /* A active-low, B active-high: released levels produce no buttons. */
    assert(rh_controller_input_sample(a, mask, a, 2048, 2048, &cal) == 0);
    /* A low and B high are both pressed. */
    assert(rh_controller_input_sample(b, mask, a, 2048, 2048, &cal) == mask);
    /* Joystick directions combine with digital GPIO button state. */
    assert(rh_controller_input_sample(0, mask, a, 4095, 2048, &cal)
           == (a | RH_BUTTON_RIGHT));
    /* Null calibration disables analog directions, not digital buttons. */
    assert(rh_controller_input_sample(mask, mask, a, 4095, 0, 0) == b);
    /* Polarity bits outside the configured button mask are ignored. */
    assert(rh_controller_input_sample(mask, mask, ~mask, 2048, 2048, &cal) == mask);
    return 0;
}
