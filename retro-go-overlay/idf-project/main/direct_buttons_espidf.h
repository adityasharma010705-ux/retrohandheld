#pragma once
#include <stdint.h>
#include "driver/gpio.h"
#define RH_DIRECT_BUTTON_COUNT 18
typedef struct { gpio_num_t pins[RH_DIRECT_BUTTON_COUNT]; int initialized; } rh_direct_buttons_t;
int rh_direct_buttons_init(rh_direct_buttons_t *b,const gpio_num_t pins[RH_DIRECT_BUTTON_COUNT]);
int rh_direct_buttons_read(const rh_direct_buttons_t *b,uint32_t *pressed);
void rh_direct_buttons_deinit(rh_direct_buttons_t *b);
