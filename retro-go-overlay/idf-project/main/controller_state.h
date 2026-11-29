#pragma once
#include <stdint.h>

/* Combine digital buttons and analog-stick direction bits into one controller state. */
uint32_t rh_controller_state(uint32_t button_bits, uint32_t joystick_bits);
