#pragma once

#include <stdint.h>
#include "launcher.h"

/* Abstract button bitmask: hardware GPIO mapping is intentionally separate. */
enum {
    RH_BUTTON_UP     = 1u << 0,
    RH_BUTTON_DOWN  = 1u << 1,
    RH_BUTTON_LEFT  = 1u << 2,
    RH_BUTTON_RIGHT = 1u << 3,
    RH_BUTTON_A     = 1u << 4,
    RH_BUTTON_B     = 1u << 5,
    RH_BUTTON_START = 1u << 6,
    RH_BUTTON_SELECT= 1u << 7
};

/* Converts newly pressed button edges into launcher actions.
 * Priority is deterministic for simultaneous presses; no GPIO assumptions. */
int rh_input_map_edges(uint32_t pressed_edges, rh_launcher_input_t *out);
