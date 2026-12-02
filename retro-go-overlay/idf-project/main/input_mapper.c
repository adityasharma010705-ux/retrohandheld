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


uint32_t rh_button_matrix_to_buttons(uint16_t matrix_pressed)
{
    static const uint32_t map[16] = {
        RH_BUTTON_UP, RH_BUTTON_DOWN, RH_BUTTON_LEFT, RH_BUTTON_RIGHT,
        RH_BUTTON_A, RH_BUTTON_B, RH_BUTTON_X, RH_BUTTON_Y,
        RH_BUTTON_L1, RH_BUTTON_L2, RH_BUTTON_R1, RH_BUTTON_R2,
        RH_BUTTON_L3, RH_BUTTON_R3, RH_BUTTON_START, RH_BUTTON_SELECT
    };
    uint32_t result = 0;
    for (unsigned i = 0; i < 16; ++i) {
        if ((matrix_pressed & (uint16_t)(1u << i)) != 0)
            result |= map[i];
    }
    return result;
}
