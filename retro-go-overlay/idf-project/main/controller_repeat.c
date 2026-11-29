#include "controller_repeat.h"

void rh_controller_repeat_init(rh_controller_repeat_state_t *state)
{
    if (state == 0) return;
    state->previous = 0;
    for (unsigned i = 0; i < RH_REPEAT_MAX_BITS; ++i) state->age[i] = 0;
}

uint32_t rh_controller_repeat_update(rh_controller_repeat_state_t *state,
                                    uint32_t held,
                                    uint8_t initial_delay,
                                    uint8_t interval)
{
    if (state == 0) return 0;
    if (initial_delay == 0) initial_delay = 1;
    if (interval == 0) interval = 1;
    uint32_t pulse = held & ~state->previous;
    for (unsigned i = 0; i < RH_REPEAT_MAX_BITS; ++i) {
        uint32_t bit = (uint32_t)1u << i;
        if ((held & bit) == 0) {
            state->age[i] = 0;
            continue;
        }
        if ((state->previous & bit) != 0) {
            if (state->age[i] < 255) ++state->age[i];
            if (state->age[i] >= initial_delay &&
                ((state->age[i] - initial_delay) % interval) == 0)
                pulse |= bit;
        } else {
            state->age[i] = 0;
        }
    }
    state->previous = held;
    return pulse;
}
