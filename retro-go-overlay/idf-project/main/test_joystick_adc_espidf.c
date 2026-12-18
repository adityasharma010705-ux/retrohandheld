#include "joystick_adc_espidf.h"
#include <assert.h>
#include <stdio.h>

static int fake_unit;
static int new_calls, config_calls, read_calls, delete_calls;
static int fail_config_channel = -1;
static int fail_read_channel = -1;
static int fail_delete;
static int configured[4];

esp_err_t adc_oneshot_new_unit(const adc_oneshot_unit_init_cfg_t *cfg,
                               adc_oneshot_unit_handle_t *unit)
{
    assert(cfg && cfg->unit_id == ADC_UNIT_1);
    assert(cfg->ulp_mode == ADC_ULP_MODE_DISABLE);
    assert(unit);
    ++new_calls;
    *unit = &fake_unit;
    return ESP_OK;
}

esp_err_t adc_oneshot_config_channel(adc_oneshot_unit_handle_t unit,
                                     adc_channel_t channel,
                                     const adc_oneshot_chan_cfg_t *cfg)
{
    assert(unit == &fake_unit);
    assert(cfg && cfg->atten == ADC_ATTEN_DB_12 && cfg->bitwidth == ADC_BITWIDTH_12);
    if (config_calls < 4) configured[config_calls] = channel;
    ++config_calls;
    return channel == fail_config_channel ? ESP_ERR_INVALID_ARG : ESP_OK;
}

esp_err_t adc_oneshot_read(adc_oneshot_unit_handle_t unit, adc_channel_t channel, int *value)
{
    assert(unit == &fake_unit && value);
    ++read_calls;
    if (channel == fail_read_channel) return ESP_ERR_INVALID_ARG;
    *value = channel * 100 + 7;
    return ESP_OK;
}

esp_err_t adc_oneshot_del_unit(adc_oneshot_unit_handle_t unit)
{
    assert(unit == &fake_unit);
    ++delete_calls;
    return fail_delete ? ESP_ERR_INVALID_STATE : ESP_OK;
}

int main(void)
{
    rh_joystick_adc_t adc = RH_JOYSTICK_ADC_INITIALIZER;
    rh_joystick_adc_reading_t reading = {0};
    const adc_channel_t channels[4] = {ADC_CHANNEL_0, ADC_CHANNEL_1, ADC_CHANNEL_3, ADC_CHANNEL_4};

    assert(rh_joystick_adc_read(&adc, &reading) == ESP_ERR_INVALID_ARG);
    assert(rh_joystick_adc_init(&adc, channels) == ESP_OK);
    assert(adc.initialized && new_calls == 1 && config_calls == 4);
    assert(configured[0] == 0 && configured[1] == 1 && configured[2] == 3 && configured[3] == 4);
    assert(rh_joystick_adc_init(&adc, channels) == ESP_ERR_INVALID_STATE);
    assert(rh_joystick_adc_read(&adc, &reading) == ESP_OK);
    assert(read_calls == 12); /* three median samples for each of four axes */
    assert(reading.left_x == 7 && reading.left_y == 107);
    assert(reading.right_x == 307 && reading.right_y == 407);

    fail_read_channel = ADC_CHANNEL_3;
    assert(rh_joystick_adc_read(&adc, &reading) == ESP_ERR_INVALID_ARG);
    fail_read_channel = -1;
    assert(rh_joystick_adc_deinit(&adc) == ESP_OK);
    assert(!adc.initialized && delete_calls == 1);
    assert(rh_joystick_adc_deinit(&adc) == ESP_ERR_INVALID_STATE);

    const adc_channel_t duplicate[4] = {0, 1, 1, 4};
    const adc_channel_t invalid[4] = {0, 1, 3, 10};
    assert(rh_joystick_adc_init(&adc, duplicate) == ESP_ERR_INVALID_ARG);
    assert(rh_joystick_adc_init(&adc, invalid) == ESP_ERR_INVALID_ARG);
    assert(rh_joystick_adc_init(&adc, NULL) == ESP_ERR_INVALID_ARG);

    fail_config_channel = ADC_CHANNEL_3;
    const int deleted_before_failure = delete_calls;
    assert(rh_joystick_adc_init(&adc, channels) == ESP_ERR_INVALID_ARG);
    assert(!adc.initialized && delete_calls == deleted_before_failure + 1);
    fail_config_channel = -1;

    /* If deleting a partially configured unit fails, retain its handle so a
     * later explicit deinit can retry instead of leaking an unreachable unit. */
    fail_config_channel = ADC_CHANNEL_3;
    fail_delete = 1;
    const int retained_delete_count = delete_calls;
    assert(rh_joystick_adc_init(&adc, channels) == ESP_ERR_INVALID_ARG);
    assert(adc.unit_created && !adc.initialized && adc.unit == &fake_unit);
    assert(rh_joystick_adc_init(&adc, channels) == ESP_ERR_INVALID_STATE);
    assert(rh_joystick_adc_deinit(&adc) == ESP_ERR_INVALID_STATE);
    assert(adc.unit_created && delete_calls == retained_delete_count + 2);
    fail_delete = 0;
    assert(rh_joystick_adc_deinit(&adc) == ESP_OK);
    assert(!adc.unit_created && !adc.initialized);
    fail_config_channel = -1;

    assert(rh_joystick_adc_init(&adc, channels) == ESP_OK);
    fail_delete = 1;
    assert(rh_joystick_adc_deinit(&adc) == ESP_ERR_INVALID_STATE);
    assert(adc.initialized);
    fail_delete = 0;
    assert(rh_joystick_adc_deinit(&adc) == ESP_OK);

    puts("ESP-IDF ADC oneshot adapter host test passed");
    return 0;
}
