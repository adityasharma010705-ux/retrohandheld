#include "controller_input.h"
#include "controller_state.h"

uint32_t rh_controller_input_sample(uint32_t gpio_levels,
                                    uint32_t gpio_button_mask,
                                    uint32_t active_low_mask,
                                    int raw_x, int raw_y,
                                    const rh_joystick_calibration_t *cal)
{
    const uint32_t active_low = active_low_mask & gpio_button_mask;
    const uint32_t active_high = gpio_button_mask & ~active_low;
    const uint32_t pressed_low = (~gpio_levels) & active_low;
    const uint32_t pressed_high = gpio_levels & active_high;
    const uint32_t buttons = pressed_low | pressed_high;
    const uint32_t joystick = rh_joystick_raw_directions(raw_x, raw_y, cal);
    return rh_controller_state(buttons, joystick);
}
