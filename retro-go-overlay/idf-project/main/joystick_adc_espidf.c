#include "joystick_adc_espidf.h"

#include <string.h>

static int valid_channels(const adc_channel_t channels[4])
{
    if (!channels) return 0;
    for (size_t i = 0; i < 4; ++i) {
        if (channels[i] < ADC_CHANNEL_0 || channels[i] > ADC_CHANNEL_9) return 0;
        for (size_t j = i + 1; j < 4; ++j) {
            if (channels[i] == channels[j]) return 0;
        }
    }
    return 1;
}

esp_err_t rh_joystick_adc_init(rh_joystick_adc_t *adc,
                               const adc_channel_t channels[4])
{
    if (!adc || !valid_channels(channels)) return ESP_ERR_INVALID_ARG;
    if (adc->unit_created || adc->initialized) return ESP_ERR_INVALID_STATE;
    memset(adc, 0, sizeof(*adc));

    adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    esp_err_t err = adc_oneshot_new_unit(&unit_config, &adc->unit);
    if (err != ESP_OK) return err;
    adc->unit_created = 1;

    adc_oneshot_chan_cfg_t channel_config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };
    for (size_t i = 0; i < 4; ++i) {
        adc->channels[i] = channels[i];
        err = adc_oneshot_config_channel(adc->unit, channels[i], &channel_config);
        if (err != ESP_OK) {
            /* Preserve the handle if cleanup itself fails so deinit can retry. */
            if (adc_oneshot_del_unit(adc->unit) == ESP_OK) {
                adc->unit = NULL;
                adc->unit_created = 0;
            }
            return err;
        }
    }

    adc->initialized = 1;
    return ESP_OK;
}

static int median_of_three(int a, int b, int c)
{
    if (a > b) { int t = a; a = b; b = t; }
    if (b > c) { int t = b; b = c; c = t; }
    if (a > b) { int t = a; a = b; b = t; }
    return b;
}

esp_err_t rh_joystick_adc_read(rh_joystick_adc_t *adc,
                               rh_joystick_adc_reading_t *reading)
{
    if (!adc || !adc->initialized || !reading) return ESP_ERR_INVALID_ARG;

    /* ESP32-S3 ADC readings can contain occasional single-sample spikes.
       A median of three costs only eight extra short ADC conversions per scan
       and prevents one noisy conversion from appearing as a joystick flick. */
    int values[4];
    for (size_t i = 0; i < 4; ++i) {
        int a, b, c;
        esp_err_t err = adc_oneshot_read(adc->unit, adc->channels[i], &a);
        if (err != ESP_OK) return err;
        err = adc_oneshot_read(adc->unit, adc->channels[i], &b);
        if (err != ESP_OK) return err;
        err = adc_oneshot_read(adc->unit, adc->channels[i], &c);
        if (err != ESP_OK) return err;
        values[i] = median_of_three(a, b, c);
    }
    reading->left_x = values[0];
    reading->left_y = values[1];
    reading->right_x = values[2];
    reading->right_y = values[3];
    return ESP_OK;
}

esp_err_t rh_joystick_adc_deinit(rh_joystick_adc_t *adc)
{
    if (!adc) return ESP_ERR_INVALID_ARG;
    if (!adc->unit_created) return ESP_ERR_INVALID_STATE;

    esp_err_t err = adc_oneshot_del_unit(adc->unit);
    if (err != ESP_OK) return err;
    adc->unit = NULL;
    adc->unit_created = 0;
    adc->initialized = 0;
    return ESP_OK;
}
