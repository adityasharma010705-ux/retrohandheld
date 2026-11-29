#include "controller_debounce.h"
void rh_controller_debounce_init(rh_controller_debounce_state_t *state)
{
    if (!state) return;
    state->stable = 0;
    state->candidate = 0;
    for (unsigned i = 0; i < RH_DEBOUNCE_BITS; ++i) state->count[i] = 0;
}
uint32_t rh_controller_debounce_update(rh_controller_debounce_state_t *state,
                                      uint32_t raw,
                                      uint8_t threshold)
{
    if (!state) return 0;
    if (threshold == 0) threshold = 1;
    for (unsigned i = 0; i < RH_DEBOUNCE_BITS; ++i) {
        uint32_t bit = (uint32_t)1u << i;
        uint8_t observed = (raw & bit) != 0;
        uint8_t candidate = (state->candidate & bit) != 0;
        if (observed != candidate) {
            if (observed) state->candidate |= bit;
            else state->candidate &= ~bit;
            state->count[i] = 1;
        } else if (state->count[i] < threshold) {
            ++state->count[i];
        }
        if (state->count[i] >= threshold) {
            if (observed) state->stable |= bit;
            else state->stable &= ~bit;
        }
    }
    return state->stable;
}
