#include "retrohandheld_input_adapter.h"
#include "config.h"
#include "input_mapper.h"
#include "retrohandheld_input_map.h"
#include "pcf8574_button_map.h"

#if RH_HARDWARE_WIRING_CONFIRMED
#include "pcf8574_espidf.h"
#include "joystick_adc_espidf.h"
#include "joystick_axes.h"
#include "joystick_mapper.h"
#include "xpt2046_spi_espidf.h"
#include "touch_controls.h"
#include "driver/gpio.h"

static rh_xpt2046_espidf_t s_touch_device;
static rh_xpt2046_transport_t s_touch_transport;
static int s_touch_ready;

static void touch_try_attach(void)
{
    if (s_touch_ready || RG_GPIO_TOUCH_CS < 0 || RG_GPIO_LCD_MISO < 0 ||
        RG_GPIO_TOUCH_CS == RG_GPIO_LCD_CS)
        return;

    /* rg_input_init runs before rg_display_init in Retro-Go. Therefore this
     * attach is retried from polling until the display has created SPI2. */
    if (rh_xpt2046_espidf_attach(&s_touch_device, SPI2_HOST,
                                 RG_GPIO_TOUCH_CS, RG_TOUCH_CLOCK_HZ) == ESP_OK) {
        s_touch_transport = rh_xpt2046_espidf_transport(&s_touch_device);
        s_touch_ready = 1;
    }
}

static uint32_t touch_read_buttons(void)
{
    if (!s_touch_ready)
        touch_try_attach();
    if (!s_touch_ready)
        return 0;

    const rh_xpt2046_calibration_t calibration = {
        .x_min = RG_TOUCH_RAW_X_MIN,
        .x_max = RG_TOUCH_RAW_X_MAX,
        .y_min = RG_TOUCH_RAW_Y_MIN,
        .y_max = RG_TOUCH_RAW_Y_MAX,
        .swap_xy = RG_TOUCH_SWAP_XY,
        .invert_x = RG_TOUCH_INVERT_X,
        .invert_y = RG_TOUCH_INVERT_Y
    };
    rh_xpt2046_sample_t sample;
    if (rh_xpt2046_read_filtered(&s_touch_transport, &sample, 3) != RH_XPT2046_OK)
        return 0;
    return rh_touch_controls_to_buttons(&sample, &calibration,
                                         RG_SCREEN_WIDTH, RG_SCREEN_HEIGHT);
}

static rh_pcf8574_t s_expander1, s_expander2;
static rh_joystick_adc_t s_adc = RH_JOYSTICK_ADC_INITIALIZER;
static int s_ready;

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
        return;
    }
    if (rh_pcf8574_init(&s_expander2, RG_PCF8574_I2C_PORT,
                        RG_GPIO_PCF8574_SDA, RG_GPIO_PCF8574_SCL,
                        RG_PCF8574_ADDR_2, RG_PCF8574_CLOCK_HZ) != 0) {
        rh_pcf8574_deinit(&s_expander1);
        return;
    }
    if (RG_GPIO_JOYSTICK_L_SW < 0 || RG_GPIO_JOYSTICK_R_SW < 0 ||
        RG_GPIO_JOYSTICK_L_SW >= GPIO_NUM_MAX ||
        RG_GPIO_JOYSTICK_R_SW >= GPIO_NUM_MAX ||
        RG_GPIO_JOYSTICK_L_SW == RG_GPIO_JOYSTICK_R_SW) {
        rh_pcf8574_deinit(&s_expander1);
        rh_pcf8574_deinit(&s_expander2);
        return;
    }
    gpio_config_t joystick_switches = {
        .pin_bit_mask = (1ULL << RG_GPIO_JOYSTICK_L_SW) |
                        (1ULL << RG_GPIO_JOYSTICK_R_SW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    if (gpio_config(&joystick_switches) != ESP_OK) {
        rh_pcf8574_deinit(&s_expander1);
        rh_pcf8574_deinit(&s_expander2);
        return;
    }
    if (rh_joystick_adc_init(&s_adc, channels) != ESP_OK) {
        rh_pcf8574_deinit(&s_expander1);
        rh_pcf8574_deinit(&s_expander2);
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
    rh_pcf8574_deinit(&s_expander1);
    rh_pcf8574_deinit(&s_expander2);
    if (s_touch_ready) {
        /* Keep the attached state if the SPI device cannot be removed; a
         * later init can continue using it instead of losing its handle. */
        if (rh_xpt2046_espidf_detach(&s_touch_device) == ESP_OK)
            s_touch_ready = 0;
    }
    s_ready = 0;
#endif
}

uint32_t rh_retrohandheld_input_read(void)
{
#if RH_HARDWARE_WIRING_CONFIRMED
    if (!s_ready)
        return 0;

    uint32_t buttons = 0;
    uint8_t levels1 = 0xFF, levels2 = 0xFF;
    /* Treat a failed expander sample as released for that bank only. This
     * avoids freezing all input (including volume/touch/joysticks) on one
     * transient I2C error, and prevents stale pressed bits being replayed. */
    const int expander1_ok = rh_pcf8574_read(&s_expander1, &levels1) == 0;
    const int expander2_ok = rh_pcf8574_read(&s_expander2, &levels2) == 0;
    buttons |= rh_pcf8574_samples_to_buttons(
        levels1, expander1_ok, levels2, expander2_ok);
    buttons |= touch_read_buttons();
    /* Joystick push switches share Retro-Go L3/R3 semantics. */
    if (gpio_get_level(RG_GPIO_JOYSTICK_L_SW) == 0)
        buttons |= RH_BUTTON_L3;
    if (gpio_get_level(RG_GPIO_JOYSTICK_R_SW) == 0)
        buttons |= RH_BUTTON_R3;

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
