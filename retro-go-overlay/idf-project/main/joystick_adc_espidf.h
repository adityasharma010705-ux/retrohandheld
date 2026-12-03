#pragma once

#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"

#define RH_JOYSTICK_ADC_INITIALIZER {0}

typedef struct {
    adc_oneshot_unit_handle_t unit;
    adc_channel_t channels[4];
    int unit_created;
    int initialized;
} rh_joystick_adc_t;

typedef struct {
    int left_x;
    int left_y;
    int right_x;
    int right_y;
} rh_joystick_adc_reading_t;

/* Uses ADC1 only to avoid ADC2/Wi-Fi resource conflicts. Channels are caller-supplied. */
esp_err_t rh_joystick_adc_init(rh_joystick_adc_t *adc,
                               const adc_channel_t channels[4]);
esp_err_t rh_joystick_adc_read(rh_joystick_adc_t *adc,
                               rh_joystick_adc_reading_t *reading);
esp_err_t rh_joystick_adc_deinit(rh_joystick_adc_t *adc);
