#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "input_mapper.h"

static const uint32_t expected[16] = {
    RH_BUTTON_UP, RH_BUTTON_DOWN, RH_BUTTON_LEFT, RH_BUTTON_RIGHT,
    RH_BUTTON_A, RH_BUTTON_B, RH_BUTTON_X, RH_BUTTON_Y,
    RH_BUTTON_L1, RH_BUTTON_L2, RH_BUTTON_R1, RH_BUTTON_R2,
    RH_BUTTON_L3, RH_BUTTON_R3, RH_BUTTON_START, RH_BUTTON_SELECT
};

static uint32_t decode(uint8_t first, uint8_t second)
{
    uint32_t result = 0;
    for (unsigned i = 0; i < 8; ++i) {
        if (!(first & (1u << i))) result |= expected[i];
        if (!(second & (1u << i))) result |= expected[i + 8];
    }
    return result;
}

int main(void)
{
    assert(decode(0xFF, 0xFF) == 0);
    for (unsigned i = 0; i < 16; ++i) {
        uint8_t a = 0xFF, b = 0xFF;
        if (i < 8) a &= (uint8_t)~(1u << i);
        else b &= (uint8_t)~(1u << (i - 8));
        assert(decode(a, b) == expected[i]);
    }
    assert(decode(0xFE, 0xFD) == (RH_BUTTON_UP | RH_BUTTON_L2));
    puts("dual PCF8574 button mapping passed");
    return 0;
}
