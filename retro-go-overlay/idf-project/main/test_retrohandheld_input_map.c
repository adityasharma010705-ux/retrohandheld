#include <assert.h>
#include <stdint.h>

#include "input_mapper.h"
#include "retrohandheld_input_map.h"

int main(void)
{
    static const struct {
        uint32_t input;
        uint32_t output;
    } cases[] = {
        {RH_BUTTON_UP,     1u << 0},
        {RH_BUTTON_RIGHT,  1u << 1},
        {RH_BUTTON_DOWN,   1u << 2},
        {RH_BUTTON_LEFT,   1u << 3},
        {RH_BUTTON_SELECT, 1u << 4},
        {RH_BUTTON_START,  1u << 5},
        {RH_BUTTON_BACK,   1u << 6},  /* MENU */
        {RH_BUTTON_QUICK_MENU, 1u << 7}, /* OPTION */
        {RH_BUTTON_A,      1u << 8},
        {RH_BUTTON_B,      1u << 9},
        {RH_BUTTON_X,      1u << 10},
        {RH_BUTTON_Y,      1u << 11},
        {RH_BUTTON_L1,     1u << 12},
        {RH_BUTTON_L2,     1u << 12},
        {RH_BUTTON_R1,     1u << 13},
        {RH_BUTTON_R2,     1u << 13},
        {RH_BUTTON_VOLUME_DOWN, 0},
        {RH_BUTTON_VOLUME_UP,   0},
    };

    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        assert(rh_retrohandheld_map_buttons(cases[i].input) == cases[i].output);

    uint32_t all_inputs = 0;
    uint32_t all_outputs = 0;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        all_inputs |= cases[i].input;
        all_outputs |= cases[i].output;
    }
    assert(rh_retrohandheld_map_buttons(all_inputs) == all_outputs);
    assert(rh_retrohandheld_map_buttons(0) == 0);

    assert(rh_retrohandheld_map_buttons(RH_BUTTON_BACK | RH_BUTTON_QUICK_MENU) ==
           ((1u << 6) | (1u << 7)));
    assert(rh_retrohandheld_map_buttons(RH_BUTTON_L3 | RH_BUTTON_R3) == 0);
    assert(rh_retrohandheld_map_buttons(RH_BUTTON_L1 | RH_BUTTON_L2) ==
           (1u << 12));
    assert(rh_retrohandheld_map_buttons(RH_BUTTON_R1 | RH_BUTTON_R2) ==
           (1u << 13));
    return 0;
}
