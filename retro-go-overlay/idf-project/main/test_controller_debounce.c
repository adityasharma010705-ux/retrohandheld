#include <assert.h>
#include "controller_debounce.h"
int main(void)
{
    rh_controller_debounce_state_t s;
    rh_controller_debounce_init(&s);
    const uint32_t a = 1u << 4;
    assert(rh_controller_debounce_update(&s, a, 3) == 0);
    assert(rh_controller_debounce_update(&s, a, 3) == 0);
    assert(rh_controller_debounce_update(&s, a, 3) == a);
    assert(rh_controller_debounce_update(&s, 0, 3) == a);
    assert(rh_controller_debounce_update(&s, a, 3) == a); /* bounce rejected */
    assert(rh_controller_debounce_update(&s, 0, 3) == a);
    assert(rh_controller_debounce_update(&s, 0, 3) == a);
    assert(rh_controller_debounce_update(&s, 0, 3) == 0);
    assert(rh_controller_debounce_update(&s, a, 0) == a); /* clamp to one */
    assert(rh_controller_debounce_update(0, a, 2) == 0);
    return 0;
}
