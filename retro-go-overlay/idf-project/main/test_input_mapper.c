#include <assert.h>
#include "input_mapper.h"

int main(void)
{
    rh_launcher_input_t out = RH_LAUNCHER_INPUT_BACK;
    assert(rh_input_map_edges(RH_BUTTON_UP, &out) == 1 && out == RH_LAUNCHER_INPUT_UP);
    assert(rh_input_map_edges(RH_BUTTON_DOWN, &out) == 1 && out == RH_LAUNCHER_INPUT_DOWN);
    assert(rh_input_map_edges(RH_BUTTON_A, &out) == 1 && out == RH_LAUNCHER_INPUT_SELECT);
    assert(rh_input_map_edges(RH_BUTTON_B, &out) == 1 && out == RH_LAUNCHER_INPUT_BACK);
    assert(rh_input_map_edges(RH_BUTTON_START, &out) == 1 && out == RH_LAUNCHER_INPUT_SELECT);
    assert(rh_input_map_edges(RH_BUTTON_SELECT, &out) == 1 && out == RH_LAUNCHER_INPUT_BACK);
    assert(rh_input_map_edges(0, &out) == 0);
    assert(rh_input_map_edges(RH_BUTTON_UP | RH_BUTTON_A, &out) == 1 && out == RH_LAUNCHER_INPUT_UP);
    assert(rh_input_map_edges(RH_BUTTON_LEFT | RH_BUTTON_RIGHT, &out) == 0);
    assert(rh_input_map_edges(RH_BUTTON_A, 0) == -1);
    return 0;
}
