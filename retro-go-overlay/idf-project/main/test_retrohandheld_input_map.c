#include <assert.h>
#include <stdint.h>

#include "input_mapper.h"
#include "retrohandheld_input_map.h"

int main(void)
{
    const uint32_t buttons = RH_BUTTON_UP | RH_BUTTON_RIGHT |
        RH_BUTTON_A | RH_BUTTON_B | RH_BUTTON_START | RH_BUTTON_SELECT |
        RH_BUTTON_L1 | RH_BUTTON_L2 | RH_BUTTON_R1 | RH_BUTTON_R2 |
        RH_BUTTON_L3 | RH_BUTTON_R3;
    const uint32_t expected = (1u << 0) | (1u << 1) | (1u << 4) |
        (1u << 5) | (1u << 6) | (1u << 7) | (1u << 8) |
        (1u << 9) | (1u << 12) | (1u << 13);
    assert(rh_retrohandheld_map_buttons(buttons) == expected);
    assert(rh_retrohandheld_map_buttons(0) == 0);
    assert(rh_retrohandheld_map_buttons(RH_BUTTON_L3) == (1u << 6));
    assert(rh_retrohandheld_map_buttons(RH_BUTTON_R3) == (1u << 7));
    return 0;
}
