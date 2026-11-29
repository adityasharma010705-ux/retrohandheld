#include "controller_state.h"

uint32_t rh_controller_state(uint32_t button_bits, uint32_t joystick_bits)
{
    return button_bits | joystick_bits;
}
