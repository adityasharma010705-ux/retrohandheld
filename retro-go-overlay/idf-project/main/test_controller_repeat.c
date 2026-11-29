#include <assert.h>
#include <stdint.h>
#include "controller_repeat.h"

int main(void)
{
    rh_controller_repeat_state_t s;
    rh_controller_repeat_init(&s);
    const uint32_t key = 1u << 3;
    assert(rh_controller_repeat_update(&s, key, 3, 2) == key); /* initial press */
    assert(rh_controller_repeat_update(&s, key, 3, 2) == 0);
    assert(rh_controller_repeat_update(&s, key, 3, 2) == 0);
    assert(rh_controller_repeat_update(&s, key, 3, 2) == key); /* delay reached */
    assert(rh_controller_repeat_update(&s, key, 3, 2) == 0);
    assert(rh_controller_repeat_update(&s, key, 3, 2) == key); /* interval */
    assert(rh_controller_repeat_update(&s, 0, 3, 2) == 0);
    assert(rh_controller_repeat_update(&s, key, 3, 2) == key); /* fresh press */
    assert(rh_controller_repeat_update(0, key, 3, 2) == 0);
    assert(rh_controller_repeat_update(&s, key, 0, 0) == key); /* zero clamps */
    return 0;
}
