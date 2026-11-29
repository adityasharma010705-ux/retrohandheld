#include "input_mapper.h"

int rh_input_map_edges(uint32_t pressed_edges, rh_launcher_input_t *out)
{
    if (!out) return -1;
    if (pressed_edges & RH_BUTTON_UP) {
        *out = RH_LAUNCHER_INPUT_UP;
        return 1;
    }
    if (pressed_edges & RH_BUTTON_DOWN) {
        *out = RH_LAUNCHER_INPUT_DOWN;
        return 1;
    }
    if (pressed_edges & RH_BUTTON_A) {
        *out = RH_LAUNCHER_INPUT_SELECT;
        return 1;
    }
    if (pressed_edges & RH_BUTTON_B) {
        *out = RH_LAUNCHER_INPUT_BACK;
        return 1;
    }
    if (pressed_edges & RH_BUTTON_START) {
        *out = RH_LAUNCHER_INPUT_SELECT;
        return 1;
    }
    if (pressed_edges & RH_BUTTON_SELECT) {
        *out = RH_LAUNCHER_INPUT_BACK;
        return 1;
    }
    return 0;
}
