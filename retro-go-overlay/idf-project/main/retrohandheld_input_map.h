#pragma once

#include <stdint.h>

uint32_t rh_retrohandheld_map_buttons(uint32_t buttons);
/* L1/R1 are direct shoulder inputs; L2/R2 are 8 Hz rapid-fire L/R. */
uint32_t rh_retrohandheld_map_buttons_with_turbo(uint32_t buttons, int turbo_on);
/* Emit OPTION only on the press edge; keep all other keys level-triggered. */
uint32_t rh_retrohandheld_option_press_edge(uint32_t keys, uint32_t *previous_keys);
