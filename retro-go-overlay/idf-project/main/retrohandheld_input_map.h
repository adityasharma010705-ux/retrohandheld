#pragma once

#include <stdint.h>

/* Map the local 16-button logical mask to Retro-Go's 14-key bit positions. */
uint32_t rh_retrohandheld_map_buttons(uint32_t buttons);
