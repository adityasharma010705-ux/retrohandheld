#include "retrohandheld_input_adapter.h"
#include "config.h"
#include "input_mapper.h"
#include "joystick_mapper.h"
#include "retrohandheld_input_map.h"
#include "controller_debounce.h"
#include "xpt2046_spi_espidf.h"
#include "touch_controls.h"
#include "pcf8574_button_map.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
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
static int s_expander1_ready;
static int s_expander2_ready;
static int s_stick_switches_ready;
static int s_adc_ready;
static int s_ready;
/* Attach XPT2046 lazily after the LCD has initialized the shared SPI2 bus. */
static rh_xpt2046_espidf_t s_touch;
static int s_touch_ready;
static rh_xpt2046_calibration_t s_touch_calibration = {
    RG_TOUCH_RAW_X_MIN, RG_TOUCH_RAW_X_MAX,
    RG_TOUCH_RAW_Y_MIN, RG_TOUCH_RAW_Y_MAX,
    RG_TOUCH_SWAP_XY, RG_TOUCH_INVERT_X, RG_TOUCH_INVERT_Y
};
/* Keep the last valid active-low expander samples across transient I2C errors.
   Treating a failed read as 0xFF would fabricate button releases. */
static uint8_t s_last_levels1 = 0xFF;
static uint8_t s_last_levels2 = 0xFF;
/* A failed I2C read must not leave MENU/OPTION logically held forever. */
static unsigned s_expander1_failures;
static unsigned s_expander2_failures;
static rh_controller_debounce_state_t s_button_debounce;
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
        return;
    const adc_channel_t channels[4] = {
        RG_ADC_JOYSTICK_LX, RG_ADC_JOYSTICK_LY,
        RG_ADC_JOYSTICK_RX, RG_ADC_JOYSTICK_RY
    };

    s_ready = 0;
    s_last_levels1 = 0xFF;
    s_last_levels2 = 0xFF;
    s_expander1_failures = 0;
    s_expander2_failures = 0;
    rh_controller_debounce_init(&s_button_debounce);
    if (RG_GPIO_PCF8574_SDA < 0 || RG_GPIO_PCF8574_SCL < 0 ||
        RG_GPIO_PCF8574_SDA >= GPIO_NUM_MAX ||
        RG_GPIO_PCF8574_SCL >= GPIO_NUM_MAX ||
        RG_GPIO_PCF8574_SDA == RG_GPIO_PCF8574_SCL ||
        RG_PCF8574_ADDR_1 == RG_PCF8574_ADDR_2 ||
        RG_PCF8574_ADDR_1 < 0x20 || RG_PCF8574_ADDR_1 > 0x27 ||
        RG_PCF8574_ADDR_2 < 0x20 || RG_PCF8574_ADDR_2 > 0x27)
        return;

    /* Initialize the two button expanders independently. A fault or wiring
       issue on one bank must not disable every physical control. */
    s_expander1_ready =
        rh_pcf8574_init(&s_expander1, RG_PCF8574_I2C_PORT,
                        RG_GPIO_PCF8574_SDA, RG_GPIO_PCF8574_SCL,
                        RG_PCF8574_ADDR_1, RG_PCF8574_CLOCK_HZ) == 0;
    if (!s_expander1_ready)
        ESP_LOGE(RH_INPUT_TAG, "PCF8574 #1 (0x%02X) unavailable",
                 RG_PCF8574_ADDR_1);

    s_expander2_ready =
        rh_pcf8574_init(&s_expander2, RG_PCF8574_I2C_PORT,
                        RG_GPIO_PCF8574_SDA, RG_GPIO_PCF8574_SCL,
                        RG_PCF8574_ADDR_2, RG_PCF8574_CLOCK_HZ) == 0;
    if (!s_expander2_ready)
        ESP_LOGE(RH_INPUT_TAG, "PCF8574 #2 (0x%02X) unavailable",
                 RG_PCF8574_ADDR_2);

    /* ADC axes are optional; keep PCF button banks alive if ADC setup fails. */
    s_adc_ready = (rh_joystick_adc_init(&s_adc, channels) == ESP_OK);
    if (!s_adc_ready)
        ESP_LOGW(RH_INPUT_TAG, "Joystick ADC unavailable; analog axes disabled");
    calibrate_joystick_centers();

    const gpio_config_t stick_switches = {
        .pin_bit_mask = (1ULL << RG_GPIO_JOYSTICK_L_SW) |
                        (1ULL << RG_GPIO_JOYSTICK_R_SW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    s_stick_switches_ready = gpio_config(&stick_switches) == ESP_OK;
    if (!s_stick_switches_ready)
        ESP_LOGW(RH_INPUT_TAG, "Joystick click switches unavailable");

    s_ready = s_expander1_ready || s_expander2_ready ||
              s_adc_ready || s_stick_switches_ready;
    if (s_ready)
        ESP_LOGI(RH_INPUT_TAG,
                 "Controller partial/full init: PCF1=%s PCF2=%s ADC=%s stick-clicks=%s",
                 s_expander1_ready ? "ready" : "failed",
                 s_expander2_ready ? "ready" : "failed",
                 s_adc_ready ? "ready" : "failed",
                 s_stick_switches_ready ? "ready" : "failed");
    else
        ESP_LOGE(RH_INPUT_TAG, "No controller input hardware initialized");
#endif
}

void rh_retrohandheld_input_deinit(void)
{
#if RH_HARDWARE_WIRING_CONFIRMED
    if (s_adc_ready && s_adc.initialized)
        (void)rh_joystick_adc_deinit(&s_adc);
    s_adc_ready = 0;
    if (s_expander1_ready)
        rh_pcf8574_deinit(&s_expander1);
    if (s_expander2_ready)
        rh_pcf8574_deinit(&s_expander2);
    s_expander1_ready = 0;
    s_expander2_ready = 0;
    s_stick_switches_ready = 0;
    if (s_touch_ready) {
        (void)rh_xpt2046_espidf_detach(&s_touch);
        s_touch_ready = 0;
    }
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

    uint8_t levels1 = s_last_levels1, levels2 = s_last_levels2;
    const int expander1_ok = s_expander1_ready && rh_pcf8574_read(&s_expander1, &levels1) == 0;
    const int expander2_ok = s_expander2_ready && rh_pcf8574_read(&s_expander2, &levels2) == 0;
    if (expander1_ok) {
        if (s_expander1_failures >= 8)
            ESP_LOGI(RH_INPUT_TAG, "PCF8574 #1 read recovered");
        s_expander1_failures = 0;
        s_last_levels1 = levels1;
    } else {
        if (s_expander1_failures < 8) ++s_expander1_failures;
        if (s_expander1_failures == 8)
            ESP_LOGW(RH_INPUT_TAG, "PCF8574 #1 read failed repeatedly; releasing its buttons");
        levels1 = s_expander1_failures >= 8 ? 0xFF : s_last_levels1;
    }
    if (expander2_ok) {
        if (s_expander2_failures >= 8)
            ESP_LOGI(RH_INPUT_TAG, "PCF8574 #2 read recovered");
        s_expander2_failures = 0;
        s_last_levels2 = levels2;
    } else {
        if (s_expander2_failures < 8) ++s_expander2_failures;
        if (s_expander2_failures == 8)
            ESP_LOGW(RH_INPUT_TAG, "PCF8574 #2 read failed repeatedly; releasing its buttons");
        levels2 = s_expander2_failures >= 8 ? 0xFF : s_last_levels2;
    }
    uint32_t buttons = rh_pcf8574_samples_to_buttons(
        levels1, 1, levels2, 1);

    /* The display owns SPI2 initialization. The first input poll happens
       after display startup, so attach touch here rather than during init. */
    if (!s_touch_ready && RG_GPIO_TOUCH_CS >= 0 && RG_GPIO_LCD_MISO >= 0) {
        if (rh_xpt2046_espidf_attach(&s_touch, RG_SCREEN_HOST,
                                     RG_GPIO_TOUCH_CS, RG_TOUCH_CLOCK_HZ) == ESP_OK) {
            s_touch_ready = 1;
            ESP_LOGI(RH_INPUT_TAG, "XPT2046 touchscreen attached (CS=%d, MISO=%d)",
                     RG_GPIO_TOUCH_CS, RG_GPIO_LCD_MISO);
        }
    }
    if (s_touch_ready) {
        rh_xpt2046_transport_t touch_transport = rh_xpt2046_espidf_transport(&s_touch);
        rh_xpt2046_sample_t touch_sample;
        if (rh_xpt2046_read_filtered(&touch_transport, &touch_sample, 3) == RH_XPT2046_OK) {
            buttons |= rh_touch_controls_to_buttons(&touch_sample, &s_touch_calibration,
                                                    RG_SCREEN_WIDTH, RG_SCREEN_HEIGHT);
        }
    }
    /* Touchscreen virtual controls are for the console UI, not the USB pad. */
    if (s_stick_switches_ready) {
        if (gpio_get_level((gpio_num_t)RG_GPIO_JOYSTICK_L_SW) == 0)
            buttons |= RH_BUTTON_L3;
        if (gpio_get_level((gpio_num_t)RG_GPIO_JOYSTICK_R_SW) == 0)
            buttons |= RH_BUTTON_R3;
    }

    *pressed = rh_controller_debounce_update(
        &s_button_debounce, buttons, RG_GAMEPAD_DEBOUNCE_PRESS);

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
        RH_JOYSTICK_L_DEADZONE,
        RH_JOYSTICK_L_INVERT_X, RH_JOYSTICK_L_INVERT_Y
    };
    const rh_joystick_calibration_t right = {
        s_centers[2], s_centers[3],
        RH_JOYSTICK_R_DEADZONE,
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
    /* 8 Hz rapid-fire: each turbo shoulder is on for half of a 125 ms cycle. */
    const int turbo_on = ((esp_timer_get_time() / 62500) & 1) == 0;
    const uint32_t keys = rh_retrohandheld_map_buttons_with_turbo(buttons, turbo_on);
    /* Keep OPTION level-triggered. rg_input.c applies its own multi-sample
       debounce to this raw state; reducing P7 to a single scan pulse makes
       that debounce discard the press, so Quick Menu never reaches Retro-Go. */
    return keys;
}
