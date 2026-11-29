#include <assert.h>
#include "controller_polling.h"
#include "input_mapper.h"

int main(void)
{
    rh_controller_poll_state_t state;
    rh_controller_poll_init(&state);
    assert(state.previous == 0);

    rh_controller_poll_result_t r = rh_controller_poll_update(&state, RH_BUTTON_A);
    assert(r.held == RH_BUTTON_A && r.pressed == RH_BUTTON_A && r.released == 0);
    r = rh_controller_poll_update(&state, RH_BUTTON_A | RH_BUTTON_RIGHT);
    assert(r.held == (RH_BUTTON_A | RH_BUTTON_RIGHT));
    assert(r.pressed == RH_BUTTON_RIGHT && r.released == 0);
    r = rh_controller_poll_update(&state, RH_BUTTON_RIGHT);
    assert(r.held == RH_BUTTON_RIGHT && r.pressed == 0 && r.released == RH_BUTTON_A);
    r = rh_controller_poll_update(&state, 0);
    assert(r.held == 0 && r.pressed == 0 && r.released == RH_BUTTON_RIGHT);
    r = rh_controller_poll_update(&state, RH_BUTTON_RIGHT);
    assert(r.pressed == RH_BUTTON_RIGHT && r.released == 0); /* fresh press */
    assert(rh_controller_poll_update(0, RH_BUTTON_A).held == 0); /* null state */
    return 0;
}
