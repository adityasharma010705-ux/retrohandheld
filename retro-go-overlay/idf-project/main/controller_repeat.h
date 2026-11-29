#pragma once
#include <stdint.h>

#define RH_REPEAT_INITIAL_DELAY 20u
#define RH_REPEAT_INTERVAL 5u
#define RH_REPEAT_MAX_BITS 32u

typedef struct {
    uint32_t previous;
    uint8_t age[RH_REPEAT_MAX_BITS];
} rh_controller_repeat_state_t;

/* Returns a pulse for newly pressed bits, then repeats held bits after the
 * initial delay. Call once per input poll. Units are poll cycles, not ms. */
void rh_controller_repeat_init(rh_controller_repeat_state_t *state);
uint32_t rh_controller_repeat_update(rh_controller_repeat_state_t *state,
                                    uint32_t held,
                                    uint8_t initial_delay,
                                    uint8_t interval);
