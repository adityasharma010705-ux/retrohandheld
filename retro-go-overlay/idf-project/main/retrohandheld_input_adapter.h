#pragma once

#include <stdint.h>

/* Raw 14-key mask consumed by Retro-Go's rg_input.c target hook. */
void rh_retrohandheld_input_init(void);
void rh_retrohandheld_input_deinit(void);
uint32_t rh_retrohandheld_input_read(void);
