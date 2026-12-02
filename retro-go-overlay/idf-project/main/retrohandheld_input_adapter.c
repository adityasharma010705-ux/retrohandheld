#include "retrohandheld_input_adapter.h"
#include "config.h"
#include "input_mapper.h"
#include "retrohandheld_input_map.h"

#if RH_HARDWARE_WIRING_CONFIRMED
#include "direct_buttons_espidf.h"
#include "joystick_adc_espidf.h"
#include "joystick_axes.h"
#include "joystick_mapper.h"
#include "rg_audio.h"

static rh_direct_buttons_t s_buttons;
static rh_joystick_adc_t s_adc = RH_JOYSTICK_ADC_INITIALIZER;
static int s_ready;
static uint32_t s_volume_candidate;
static uint32_t s_volume_stable;
static uint8_t s_volume_candidate_samples;

static void handle_volume_button_edges(uint32_t buttons)
{
    const uint32_t volume_mask = RH_BUTTON_VOLUME_DOWN | RH_BUTTON_VOLUME_UP;
    const uint32_t sampled = buttons & volume_mask;

    /* Require three matching 10 ms polls before accepting a volume transition.
     * The other controller keys use Retro-Go's normal input debounce loop. */
    if (sampled != s_volume_candidate) {
        s_volume_candidate = sampled;
        s_volume_candidate_samples = 1;
        return;
    }
    if (s_volume_candidate_samples < 3)
        ++s_volume_candidate_samples;
    if (s_volume_candidate_samples < 3 || sampled == s_volume_stable)
        return;

    const uint32_t pressed_edges = sampled & ~s_volume_stable;
    s_volume_stable = sampled;

    /* rg_input's standard key enum has only 14 entries. Handle the two
     * extra volume controls here, after direct-button polling and before
     * the regular Retro-Go input debounce path. */
    if (!pressed_edges || !rg_audio_get_driver())
        return;

    if ((pressed_edges & volume_mask) == volume_mask)
        return; /* Simultaneous volume presses cancel each other. */

    int volume = rg_audio_get_volume();
    if (pressed_edges & RH_BUTTON_VOLUME_UP)
        volume += 5;
    else if (pressed_edges & RH_BUTTON_VOLUME_DOWN)
        volume -= 5;

    rg_audio_set_volume(volume); /* Retro-Go clamps and persists 0..100%. */
}
#endif

void rh_retrohandheld_input_init(void)
{
#if RH_HARDWARE_WIRING_CONFIRMED
    const gpio_num_t pins[RH_DIRECT_BUTTON_COUNT] = {
        RG_GPIO_BTN_UP, RG_GPIO_BTN_DOWN, RG_GPIO_BTN_LEFT, RG_GPIO_BTN_RIGHT,
        RG_GPIO_BTN_A, RG_GPIO_BTN_B, RG_GPIO_BTN_X, RG_GPIO_BTN_Y,
        RG_GPIO_BTN_L1, RG_GPIO_BTN_L2, RG_GPIO_BTN_R1, RG_GPIO_BTN_R2,
        RG_GPIO_BTN_L3, RG_GPIO_BTN_R3, RG_GPIO_BTN_START, RG_GPIO_BTN_SELECT,
        RG_GPIO_BTN_VOLUME_DOWN, RG_GPIO_BTN_VOLUME_UP
    };
    const adc_channel_t channels[4] = {
        RG_ADC_JOYSTICK_LX, RG_ADC_JOYSTICK_LY,
        RG_ADC_JOYSTICK_RX, RG_ADC_JOYSTICK_RY
    };

    s_ready = 0;
    s_volume_candidate = 0;
    s_volume_stable = 0;
    s_volume_candidate_samples = 0;
    if (rh_direct_buttons_init(&s_buttons, pins) != 0)
        return;
    if (rh_joystick_adc_init(&s_adc, channels) != ESP_OK)
    {
        rh_direct_buttons_deinit(&s_buttons);
        return;
    }
    s_ready = 1;
#endif
}

void rh_retrohandheld_input_deinit(void)
{
#if RH_HARDWARE_WIRING_CONFIRMED
    if (s_adc.initialized)
        (void)rh_joystick_adc_deinit(&s_adc);
    rh_direct_buttons_deinit(&s_buttons);
    s_ready = 0;
    s_volume_candidate = 0;
    s_volume_stable = 0;
    s_volume_candidate_samples = 0;
#endif
}

uint32_t rh_retrohandheld_input_read(void)
{
#if RH_HARDWARE_WIRING_CONFIRMED
    if (!s_ready)
        return 0;

    uint32_t buttons = 0;
    if (rh_direct_buttons_read(&s_buttons, &buttons) != 0)
        return 0;

    handle_volume_button_edges(buttons);

    rh_joystick_adc_reading_t reading;
    if (rh_joystick_adc_read(&s_adc, &reading) == ESP_OK)
    {
        const int raw[4] = {
            reading.left_x, reading.left_y, reading.right_x, reading.right_y
        };
        const rh_joystick_calibration_t left = {
            RH_JOYSTICK_L_CENTER_X, RH_JOYSTICK_L_CENTER_Y,
            RH_JOYSTICK_L_DEADZONE, RH_JOYSTICK_L_INVERT_X,
            RH_JOYSTICK_L_INVERT_Y
        };
        const rh_joystick_calibration_t right = {
            RH_JOYSTICK_R_CENTER_X, RH_JOYSTICK_R_CENTER_Y,
            RH_JOYSTICK_R_DEADZONE, RH_JOYSTICK_R_INVERT_X,
            RH_JOYSTICK_R_INVERT_Y
        };
        rh_joystick_axes_t axes;
        if (rh_joystick_axes_from_raw(raw, &left, &right, &axes) == 0)
        {
            buttons |= rh_dual_joystick_directions(
                axes.left_x, axes.left_y, axes.right_x, axes.right_y,
                RH_JOYSTICK_DIGITAL_THRESHOLD);
        }
    }
    return rh_retrohandheld_map_buttons(buttons);
#else
    return 0;
#endif
}
