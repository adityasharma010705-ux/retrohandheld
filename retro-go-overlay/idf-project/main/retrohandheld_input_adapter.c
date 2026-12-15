#include "retrohandheld_input_adapter.h"
#include "config.h"
#include "input_mapper.h"
#include "joystick_mapper.h"
#include "retrohandheld_input_map.h"
#include "pcf8574_button_map.h"
#include "esp_rom_sys.h"
#include "esp_log.h"

static const char *RH_INPUT_TAG = "rh_input";

#if RH_HARDWARE_WIRING_CONFIRMED
#include "driver/gpio.h"
#endif

#if RH_HARDWARE_WIRING_CONFIRMED
#include "pcf8574_espidf.h"
#include "joystick_adc_espidf.h"
#include "joystick_axes.h"
static rh_pcf8574_t s_expander1, s_expander2;
static rh_joystick_adc_t s_adc = RH_JOYSTICK_ADC_INITIALIZER;
static int s_adc_ready;
static int s_ready;
static int s_centers[4] = {
    RH_JOYSTICK_L_CENTER_X, RH_JOYSTICK_L_CENTER_Y,
    RH_JOYSTICK_R_CENTER_X, RH_JOYSTICK_R_CENTER_Y
};

/* Calibrate only at startup, with both sticks released. If sampling fails,
   keep the configured fallback centres and preserve button operation. */
static void calibrate_joystick_centers(void)
{
    if (!s_adc_ready)
        return;
    int64_t sums[4] = {0, 0, 0, 0};
    const unsigned samples = 24;
    for (unsigned i = 0; i < samples; ++i) {
        rh_joystick_adc_reading_t reading;
        if (rh_joystick_adc_read(&s_adc, &reading) != ESP_OK)
            return;
        sums[0] += reading.left_x;
        sums[1] += reading.left_y;
        sums[2] += reading.right_x;
        sums[3] += reading.right_y;
        esp_rom_delay_us(2000);
    }
    for (unsigned i = 0; i < 4; ++i) {
        const int center = (int)(sums[i] / samples);
        if (center >= 200 && center <= 3895)
            s_centers[i] = center;
    }
}

#endif

void rh_retrohandheld_input_init(void)
{
#if RH_HARDWARE_WIRING_CONFIRMED
    if (s_ready)
        return; /* Prevent a second init from clobbering live driver handles. */
    const adc_channel_t channels[4] = {
        RG_ADC_JOYSTICK_LX, RG_ADC_JOYSTICK_LY,
        RG_ADC_JOYSTICK_RX, RG_ADC_JOYSTICK_RY
    };

    s_ready = 0;
    if (RG_GPIO_PCF8574_SDA < 0 || RG_GPIO_PCF8574_SCL < 0 ||
        RG_GPIO_PCF8574_SDA >= GPIO_NUM_MAX ||
        RG_GPIO_PCF8574_SCL >= GPIO_NUM_MAX ||
        RG_GPIO_PCF8574_SDA == RG_GPIO_PCF8574_SCL ||
        RG_PCF8574_ADDR_1 == RG_PCF8574_ADDR_2 ||
        RG_PCF8574_ADDR_1 < 0x20 || RG_PCF8574_ADDR_1 > 0x27 ||
        RG_PCF8574_ADDR_2 < 0x20 || RG_PCF8574_ADDR_2 > 0x27)
        return;

    if (rh_pcf8574_init(&s_expander1, RG_PCF8574_I2C_PORT,
                        RG_GPIO_PCF8574_SDA, RG_GPIO_PCF8574_SCL,
                        RG_PCF8574_ADDR_1, RG_PCF8574_CLOCK_HZ) != 0) {
        ESP_LOGE(RH_INPUT_TAG, "Controller disabled: PCF8574 #1 (0x%02X) init failed",
                 RG_PCF8574_ADDR_1);
        return;
    }
    if (rh_pcf8574_init(&s_expander2, RG_PCF8574_I2C_PORT,
                        RG_GPIO_PCF8574_SDA, RG_GPIO_PCF8574_SCL,
                        RG_PCF8574_ADDR_2, RG_PCF8574_CLOCK_HZ) != 0) {
        ESP_LOGE(RH_INPUT_TAG, "Controller disabled: PCF8574 #2 (0x%02X) init failed",
                 RG_PCF8574_ADDR_2);
        rh_pcf8574_deinit(&s_expander1);
        return;
    }
    /* Keep the physical-button path alive even if an ADC channel fails.
       A joystick ADC fault must never suppress both PCF8574 button banks. */
    s_adc_ready = (rh_joystick_adc_init(&s_adc, channels) == ESP_OK);
    calibrate_joystick_centers();
    const gpio_config_t stick_switches = {
        .pin_bit_mask = (1ULL << RG_GPIO_JOYSTICK_L_SW) |
                        (1ULL << RG_GPIO_JOYSTICK_R_SW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    esp_err_t gpio_err = gpio_config(&stick_switches);
    if (gpio_err != ESP_OK) {
        ESP_LOGE(RH_INPUT_TAG, "Joystick switch GPIO setup failed: %s",
                 esp_err_to_name(gpio_err));
        if (s_adc_ready)
            (void)rh_joystick_adc_deinit(&s_adc);
        s_adc_ready = 0;
        rh_pcf8574_deinit(&s_expander1);
        rh_pcf8574_deinit(&s_expander2);
        return;
    }
    s_ready = 1;
    ESP_LOGI(RH_INPUT_TAG, "Physical controller ready; PCF8574 addresses 0x%02X and 0x%02X, ADC %s",
             RG_PCF8574_ADDR_1, RG_PCF8574_ADDR_2, s_adc_ready ? "ready" : "unavailable");
#endif
}

void rh_retrohandheld_input_deinit(void)
{
#if RH_HARDWARE_WIRING_CONFIRMED
    if (s_adc_ready && s_adc.initialized)
        (void)rh_joystick_adc_deinit(&s_adc);
    s_adc_ready = 0;
    rh_pcf8574_deinit(&s_expander1);
    rh_pcf8574_deinit(&s_expander2);
    s_ready = 0;
#endif
}

int rh_retrohandheld_input_read_gamepad(uint32_t *pressed, int16_t axes_out[4])
{
    if (!pressed || !axes_out)
        return -1;
    *pressed = 0;
    for (unsigned i = 0; i < 4; ++i)
        axes_out[i] = 0;

#if RH_HARDWARE_WIRING_CONFIRMED
    if (!s_ready)
        return -2;

    uint8_t levels1 = 0xFF, levels2 = 0xFF;
    const int expander1_ok = rh_pcf8574_read(&s_expander1, &levels1) == 0;
    const int expander2_ok = rh_pcf8574_read(&s_expander2, &levels2) == 0;
    uint32_t buttons = rh_pcf8574_samples_to_buttons(
        levels1, expander1_ok, levels2, expander2_ok);
    /* Touchscreen virtual controls are for the console UI, not the USB pad. */
    if (gpio_get_level((gpio_num_t)RG_GPIO_JOYSTICK_L_SW) == 0)
        buttons |= RH_BUTTON_L3;
    if (gpio_get_level((gpio_num_t)RG_GPIO_JOYSTICK_R_SW) == 0)
        buttons |= RH_BUTTON_R3;

    *pressed = buttons;

    /* ADC is optional for the digital controller. If it fails, report all
       physical buttons and neutral axes instead of dropping the whole pad. */
    if (!s_adc_ready)
        return 0;
    rh_joystick_adc_reading_t reading;
    if (rh_joystick_adc_read(&s_adc, &reading) != ESP_OK)
        return 0;

    const int raw[4] = {
        reading.left_x, reading.left_y, reading.right_x, reading.right_y
    };
    const rh_joystick_calibration_t left = {
        s_centers[0], s_centers[1],
        (RH_JOYSTICK_L_DEADZONE > 180 ? RH_JOYSTICK_L_DEADZONE : 180),
        RH_JOYSTICK_L_INVERT_X, RH_JOYSTICK_L_INVERT_Y
    };
    const rh_joystick_calibration_t right = {
        s_centers[2], s_centers[3],
        (RH_JOYSTICK_R_DEADZONE > 180 ? RH_JOYSTICK_R_DEADZONE : 180),
        RH_JOYSTICK_R_INVERT_X, RH_JOYSTICK_R_INVERT_Y
    };
    rh_joystick_axes_t axes;
    if (rh_joystick_axes_from_raw(raw, &left, &right, &axes) != 0)
        return -4;

    axes_out[0] = axes.left_x;
    axes_out[1] = axes.left_y;
    axes_out[2] = axes.right_x;
    axes_out[3] = axes.right_y;
    return 0;
#else
    return -5;
#endif
}

uint32_t rh_retrohandheld_input_read(void)
{
    uint32_t buttons = 0;
    int16_t axes[4] = {0, 0, 0, 0};
    if (rh_retrohandheld_input_read_gamepad(&buttons, axes) != 0)
        return 0;

    buttons |= rh_dual_joystick_directions(
        axes[0], axes[1], axes[2], axes[3],
        RH_JOYSTICK_DIGITAL_THRESHOLD);
    return rh_retrohandheld_map_buttons(buttons);
}
