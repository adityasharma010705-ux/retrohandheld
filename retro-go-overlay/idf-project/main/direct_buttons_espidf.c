#include "direct_buttons_espidf.h"

#include <string.h>

#include "input_mapper.h"

static const uint32_t s_button_bits[RH_DIRECT_BUTTON_COUNT] = {
    RH_BUTTON_UP,
    RH_BUTTON_DOWN,
    RH_BUTTON_LEFT,
    RH_BUTTON_RIGHT,
    RH_BUTTON_A,
    RH_BUTTON_B,
    RH_BUTTON_X,
    RH_BUTTON_Y,
    RH_BUTTON_L1,
    RH_BUTTON_L2,
    RH_BUTTON_R1,
    RH_BUTTON_R2,
    RH_BUTTON_L3,
    RH_BUTTON_R3,
    RH_BUTTON_START,
    RH_BUTTON_SELECT,
    RH_BUTTON_VOLUME_DOWN,
    RH_BUTTON_VOLUME_UP,
};

int rh_direct_buttons_init(
    rh_direct_buttons_t *buttons,
    const gpio_num_t pins[RH_DIRECT_BUTTON_COUNT])
{
    if (buttons == NULL || pins == NULL) {
        return -1;
    }

    memset(buttons, 0, sizeof(*buttons));

    uint64_t pin_mask = 0;
    for (size_t i = 0; i < RH_DIRECT_BUTTON_COUNT; ++i) {
        if (pins[i] < 0 || pins[i] >= GPIO_NUM_MAX) {
            return -1;
        }

        for (size_t j = 0; j < i; ++j) {
            if (pins[i] == pins[j]) {
                return -1;
            }
        }

        buttons->pins[i] = pins[i];
        pin_mask |= (UINT64_C(1) << (unsigned)pins[i]);
    }

    const gpio_config_t config = {
        .pin_bit_mask = pin_mask,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    if (gpio_config(&config) != ESP_OK) {
        return -1;
    }

    buttons->initialized = 1;
    return 0;
}

int rh_direct_buttons_read(const rh_direct_buttons_t *buttons,
                           uint32_t *pressed)
{
    if (buttons == NULL || !buttons->initialized || pressed == NULL) {
        return -1;
    }

    uint32_t value = 0;
    for (size_t i = 0; i < RH_DIRECT_BUTTON_COUNT; ++i) {
        const int level = gpio_get_level(buttons->pins[i]);
        if (level < 0) {
            return -1;
        }
        if (level == 0) {
            value |= s_button_bits[i];
        }
    }

    *pressed = value;
    return 0;
}

void rh_direct_buttons_deinit(rh_direct_buttons_t *buttons)
{
    if (buttons == NULL) {
        return;
    }

    if (buttons->initialized) {
        for (size_t i = 0; i < RH_DIRECT_BUTTON_COUNT; ++i) {
            (void)gpio_reset_pin(buttons->pins[i]);
        }
    }

    buttons->initialized = 0;
}
