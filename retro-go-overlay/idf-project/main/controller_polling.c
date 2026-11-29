#include "controller_polling.h"

void rh_controller_poll_init(rh_controller_poll_state_t *state)
{
    if (state != 0) state->previous = 0;
}

rh_controller_poll_result_t rh_controller_poll_update(rh_controller_poll_state_t *state,
                                                     uint32_t current)
{
    rh_controller_poll_result_t result = {0, 0, 0};
    if (state == 0) return result;
    result.held = current;
    result.pressed = current & ~state->previous;
    result.released = state->previous & ~current;
    state->previous = current;
    return result;
}
