#pragma once

#include <stdint.h>

/* Retro-Go standard controls occupy bits 0..13; volume events are reserved
 * in the adapter namespace for the application audio layer. */
#define RH_RETROHANDHELD_KEY_VOLUME_DOWN (1u << 14)
#define RH_RETROHANDHELD_KEY_VOLUME_UP   (1u << 15)

uint32_t rh_retrohandheld_map_buttons(uint32_t buttons);
