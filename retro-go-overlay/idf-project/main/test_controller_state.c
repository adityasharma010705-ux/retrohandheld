#include <assert.h>
#include "controller_state.h"
#include "input_mapper.h"

int main(void)
{
    assert(rh_controller_state(0, 0) == 0);
    assert(rh_controller_state(RH_BUTTON_A, 0) == RH_BUTTON_A);
    assert(rh_controller_state(RH_BUTTON_UP, RH_BUTTON_RIGHT) ==
           (RH_BUTTON_UP | RH_BUTTON_RIGHT));
    assert(rh_controller_state(RH_BUTTON_A | RH_BUTTON_START, RH_BUTTON_DOWN) ==
           (RH_BUTTON_A | RH_BUTTON_START | RH_BUTTON_DOWN));
    /* Both sources may report the same direction; union remains stable. */
    assert(rh_controller_state(RH_BUTTON_LEFT, RH_BUTTON_LEFT) == RH_BUTTON_LEFT);
    return 0;
}
