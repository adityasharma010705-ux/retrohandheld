#pragma once
#include <stdint.h>
#include "controller_debounce.h"
#include "controller_input.h"
#include "controller_polling.h"
#include "controller_repeat.h"

/* Board-neutral input pipeline. Hardware code supplies GPIO levels and ADC
 * readings; this module applies polarity, joystick mapping, debounce, edge
 * detection, and optional repeat without assuming any pin assignments.
 */
typedef struct {
    uint32_t gpio_button_mask;
    uint32_t active_low_mask;
    const rh_joystick_calibration_t *calibration;
    uint8_t debounce_threshold;
    uint32_t repeat_mask;
    uint8_t repeat_initial_delay;
    uint8_t repeat_interval;
} rh_controller_runtime_config_t;

typedef struct {
    uint32_t held;
    uint32_t pressed;
    uint32_t released;
    uint32_t repeat;
    /* One-shot action bits plus repeat pulses for repeat-enabled controls. */
    uint32_t actions;
} rh_controller_runtime_result_t;

typedef struct {
    rh_controller_debounce_state_t debounce;
    rh_controller_poll_state_t polling;
    rh_controller_repeat_state_t repeat;
} rh_controller_runtime_state_t;

void rh_controller_runtime_init(rh_controller_runtime_state_t *state);
rh_controller_runtime_result_t rh_controller_runtime_update(
    rh_controller_runtime_state_t *state,
    const rh_controller_runtime_config_t *config,
    uint32_t gpio_levels, int raw_x, int raw_y);
