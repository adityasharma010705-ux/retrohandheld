#pragma once

#include <stdint.h>
#include "joystick_mapper.h"

/* GPIO levels are supplied by the board driver; no pin numbers are assumed.
 * gpio_button_mask selects which bits correspond to buttons.
 * active_low_mask marks buttons electrically pressed when their level is zero.
 */
uint32_t rh_controller_input_sample(uint32_t gpio_levels,
                                    uint32_t gpio_button_mask,
                                    uint32_t active_low_mask,
                                    int raw_x, int raw_y,
                                    const rh_joystick_calibration_t *cal);
