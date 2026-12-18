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
        {RH_BUTTON_BACK,   1u << 6},
        {RH_BUTTON_QUICK_MENU, 1u << 7},
        {RH_BUTTON_A,      1u << 8},
        {RH_BUTTON_B,      1u << 9},
        {RH_BUTTON_X,      1u << 10},
        {RH_BUTTON_Y,      1u << 11},
        {RH_BUTTON_L1,     1u << 12},
        {RH_BUTTON_R1,     1u << 13},
        {RH_BUTTON_L2,     0},
        {RH_BUTTON_R2,     0},
    };

    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        assert(rh_retrohandheld_map_buttons(cases[i].input) == cases[i].output);

    assert(rh_retrohandheld_map_buttons_with_turbo(RH_BUTTON_L2, 0) == 0);
    assert(rh_retrohandheld_map_buttons_with_turbo(RH_BUTTON_L2, 1) == (1u << 12));
    assert(rh_retrohandheld_map_buttons_with_turbo(RH_BUTTON_R2, 0) == 0);
    assert(rh_retrohandheld_map_buttons_with_turbo(RH_BUTTON_R2, 1) == (1u << 13));
    assert(rh_retrohandheld_map_buttons_with_turbo(
               RH_BUTTON_L1 | RH_BUTTON_L2 | RH_BUTTON_R1 | RH_BUTTON_R2, 0) ==
           ((1u << 12) | (1u << 13)));
    assert(rh_retrohandheld_map_buttons_with_turbo(
               RH_BUTTON_L2 | RH_BUTTON_R2, 1) ==
           ((1u << 12) | (1u << 13)));
    assert(rh_retrohandheld_map_buttons(0) == 0);
    assert(rh_retrohandheld_map_buttons(RH_BUTTON_L3 | RH_BUTTON_R3) == 0);

    /* OPTION must be a one-shot event until P7 is released. */
    uint32_t previous = 0;
    const uint32_t option = 1u << 7;
    assert(rh_retrohandheld_option_press_edge(option, &previous) == option);
    assert(rh_retrohandheld_option_press_edge(option, &previous) == 0);
    assert(rh_retrohandheld_option_press_edge(option | (1u << 8), &previous) == (1u << 8));
    assert(rh_retrohandheld_option_press_edge(0, &previous) == 0);
    assert(rh_retrohandheld_option_press_edge(option, &previous) == option);

    /* Other buttons remain level-triggered. */
    previous = 0;
    assert(rh_retrohandheld_option_press_edge(1u << 6, &previous) == (1u << 6));
    assert(rh_retrohandheld_option_press_edge(1u << 6, &previous) == (1u << 6));
    return 0;
}
