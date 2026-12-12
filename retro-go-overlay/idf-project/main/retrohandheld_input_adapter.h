#pragma once

#include <stdint.h>

/* Raw 14-key mask consumed by Retro-Go's rg_input.c target hook. */
void rh_retrohandheld_input_init(void);
void rh_retrohandheld_input_deinit(void);
uint32_t rh_retrohandheld_input_read(void);

/* Snapshot for native USB HID: logical button flags plus normalized LX/LY/RX/RY. */
int rh_retrohandheld_input_read_gamepad(uint32_t *pressed, int16_t axes[4]);
