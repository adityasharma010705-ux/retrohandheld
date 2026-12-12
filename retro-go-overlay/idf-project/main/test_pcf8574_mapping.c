#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "input_mapper.h"
#include "pcf8574_button_map.h"

static const uint32_t expected[16] = {
    RH_BUTTON_UP, RH_BUTTON_DOWN, RH_BUTTON_LEFT, RH_BUTTON_RIGHT,
    RH_BUTTON_A, RH_BUTTON_B, RH_BUTTON_X, RH_BUTTON_Y,
    RH_BUTTON_L1, RH_BUTTON_L2, RH_BUTTON_R1, RH_BUTTON_R2,
    RH_BUTTON_START, RH_BUTTON_SELECT, RH_BUTTON_BACK, RH_BUTTON_QUICK_MENU
};

int main(void)
{
    assert(rh_pcf8574_levels_to_buttons(0xFF, 0xFF) == 0);
    for (unsigned i = 0; i < 16; ++i) {
        uint8_t a = 0xFF, b = 0xFF;
        if (i < 8) a &= (uint8_t)~(1u << i);
        else b &= (uint8_t)~(1u << (i - 8));
        assert(rh_pcf8574_levels_to_buttons(a, b) == expected[i]);
    }
    assert(rh_pcf8574_levels_to_buttons(0xFE, 0xFD) ==
           (RH_BUTTON_UP | RH_BUTTON_L2));
    /* A failed expander releases only its own eight buttons. */
    assert(rh_pcf8574_samples_to_buttons(0xFE, 0, 0xFD, 1) == RH_BUTTON_L2);
    assert(rh_pcf8574_samples_to_buttons(0xFE, 1, 0xFD, 0) == RH_BUTTON_UP);
    assert(rh_pcf8574_samples_to_buttons(0x00, 0, 0x00, 0) == 0);
    assert(rh_pcf8574_levels_to_buttons(0x00, 0x00) ==
           (RH_BUTTON_UP | RH_BUTTON_DOWN | RH_BUTTON_LEFT |
            RH_BUTTON_RIGHT | RH_BUTTON_A | RH_BUTTON_B |
            RH_BUTTON_X | RH_BUTTON_Y | RH_BUTTON_L1 |
            RH_BUTTON_L2 | RH_BUTTON_R1 | RH_BUTTON_R2 |
            RH_BUTTON_BACK | RH_BUTTON_QUICK_MENU | RH_BUTTON_START |
            RH_BUTTON_SELECT));
    puts("dual PCF8574 button mapping passed");
    return 0;
}
