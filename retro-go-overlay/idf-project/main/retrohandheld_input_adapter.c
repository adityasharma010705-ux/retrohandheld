#include "retrohandheld_input_adapter.h"

#include "config.h"
#include "input_mapper.h"
#include "retrohandheld_input_map.h"

#if RH_HARDWARE_WIRING_CONFIRMED
#include "button_matrix_espidf.h"
#include "joystick_adc_espidf.h"
#include "joystick_axes.h"
#include "joystick_mapper.h"

static rh_button_matrix_espidf_t s_matrix;
static rh_joystick_adc_t s_joystick_adc = RH_JOYSTICK_ADC_INITIALIZER;
static int s_ready;

#endif

void rh_retrohandheld_input_init(void)
{
#if RH_HARDWARE_WIRING_CONFIRMED
    const gpio_num_t rows[4] = {
        RG_GPIO_BTN_ROW0, RG_GPIO_BTN_ROW1, RG_GPIO_BTN_ROW2, RG_GPIO_BTN_ROW3
    };
    const gpio_num_t columns[4] = {
        RG_GPIO_BTN_COL0, RG_GPIO_BTN_COL1, RG_GPIO_BTN_COL2, RG_GPIO_BTN_COL3
    };
    const adc_channel_t channels[4] = {
        RG_ADC_JOYSTICK_LX, RG_ADC_JOYSTICK_LY,
        RG_ADC_JOYSTICK_RX, RG_ADC_JOYSTICK_RY
    };

    s_ready = 0;
    if (rh_button_matrix_espidf_init(&s_matrix, rows, columns) != 0)
        return;
    if (rh_joystick_adc_init(&s_joystick_adc, channels) != ESP_OK) {
        rh_button_matrix_espidf_deinit(&s_matrix);
        return;
    }
    s_ready = 1;
#else
    /* Safe no-op until the exact GPIO and ADC map has been verified. */
#endif
}

void rh_retrohandheld_input_deinit(void)
{
#if RH_HARDWARE_WIRING_CONFIRMED
    if (s_joystick_adc.initialized)
        (void)rh_joystick_adc_deinit(&s_joystick_adc);
    if (s_matrix.initialized)
        rh_button_matrix_espidf_deinit(&s_matrix);
    s_ready = 0;
#endif
}

uint32_t rh_retrohandheld_input_read(void)
{
#if RH_HARDWARE_WIRING_CONFIRMED
    if (!s_ready) return 0;

    uint16_t matrix_pressed = 0;
    if (rh_button_matrix_espidf_scan(&s_matrix, &matrix_pressed) != 0)
        return 0;

    uint32_t buttons = rh_button_matrix_to_buttons(matrix_pressed);
    rh_joystick_adc_reading_t reading;
    if (rh_joystick_adc_read(&s_joystick_adc, &reading) == ESP_OK) {
        const int raw[4] = {
            reading.left_x, reading.left_y, reading.right_x, reading.right_y
        };
        const rh_joystick_calibration_t left = {
            RH_JOYSTICK_L_CENTER_X, RH_JOYSTICK_L_CENTER_Y,
            RH_JOYSTICK_L_DEADZONE, RH_JOYSTICK_L_INVERT_X, RH_JOYSTICK_L_INVERT_Y
        };
        const rh_joystick_calibration_t right = {
            RH_JOYSTICK_R_CENTER_X, RH_JOYSTICK_R_CENTER_Y,
            RH_JOYSTICK_R_DEADZONE, RH_JOYSTICK_R_INVERT_X, RH_JOYSTICK_R_INVERT_Y
        };
        rh_joystick_axes_t axes;
        if (rh_joystick_axes_from_raw(raw, &left, &right, &axes) == 0)
            buttons |= rh_dual_joystick_directions(axes.left_x, axes.left_y,
                                                   axes.right_x, axes.right_y,
                                                   RH_JOYSTICK_DIGITAL_THRESHOLD);
    }

    return rh_retrohandheld_map_buttons(buttons);
#else
    return 0;
#endif
}
