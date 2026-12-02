#pragma once

#include <stdint.h>

/* Convert two PCF8574T active-low port samples to the logical 16-button mask.
 * A released input is HIGH; a pressed switch pulls its pin LOW to common GND. */
uint32_t rh_pcf8574_levels_to_buttons(uint8_t levels1, uint8_t levels2);
