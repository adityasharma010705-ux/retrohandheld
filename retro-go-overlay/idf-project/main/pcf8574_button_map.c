#include "pcf8574_button_map.h"
#include "input_mapper.h"

static const uint32_t bits[16] = {
    RH_BUTTON_UP, RH_BUTTON_DOWN, RH_BUTTON_LEFT, RH_BUTTON_RIGHT,
    RH_BUTTON_A, RH_BUTTON_B, RH_BUTTON_X, RH_BUTTON_Y,
    RH_BUTTON_L1, RH_BUTTON_L2, RH_BUTTON_R1, RH_BUTTON_R2,
    RH_BUTTON_START, RH_BUTTON_SELECT, RH_BUTTON_BACK, RH_BUTTON_QUICK_MENU
};

uint32_t rh_pcf8574_samples_to_buttons(uint8_t levels1, int bank1_ok,
                                        uint8_t levels2, int bank2_ok)
{
    if (!bank1_ok) levels1 = 0xFF;
    if (!bank2_ok) levels2 = 0xFF;
    uint32_t buttons = 0;
    for (unsigned i = 0; i < 8; ++i) {
        if ((levels1 & (1u << i)) == 0)
            buttons |= bits[i];
        /* PCF #2 P7 is intentionally ignored: it caused a reset in the
         * user's known-good ArduinoDroid hardware test. */
        if (i != 7 && (levels2 & (1u << i)) == 0)
            buttons |= bits[i + 8];
    }
    return buttons;
}

uint32_t rh_pcf8574_levels_to_buttons(uint8_t levels1, uint8_t levels2)
{
    return rh_pcf8574_samples_to_buttons(levels1, 1, levels2, 1);
}
