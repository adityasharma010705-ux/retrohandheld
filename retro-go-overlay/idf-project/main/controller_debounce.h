#pragma once
#include <stdint.h>
#define RH_DEBOUNCE_BITS 32u
typedef struct {
    uint32_t stable;
    uint32_t candidate;
    uint8_t count[RH_DEBOUNCE_BITS];
} rh_controller_debounce_state_t;
void rh_controller_debounce_init(rh_controller_debounce_state_t *state);
/* Returns debounced held-state. threshold is consecutive samples (minimum 1). */
uint32_t rh_controller_debounce_update(rh_controller_debounce_state_t *state,
                                      uint32_t raw,
                                      uint8_t threshold);
