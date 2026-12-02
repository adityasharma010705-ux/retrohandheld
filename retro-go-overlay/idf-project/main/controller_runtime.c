#include "controller_runtime.h"
#include "input_mapper.h"

void rh_controller_runtime_init(rh_controller_runtime_state_t *state)
{
    if (state == 0) return;
    rh_controller_debounce_init(&state->debounce);
    rh_controller_poll_init(&state->polling);
    rh_controller_repeat_init(&state->repeat);
}

rh_controller_runtime_result_t rh_controller_runtime_update(
    rh_controller_runtime_state_t *state,
    const rh_controller_runtime_config_t *config,
    uint32_t gpio_levels, int raw_x, int raw_y)
{
    rh_controller_runtime_result_t result = {0, 0, 0, 0, 0};
    if (state == 0 || config == 0) return result;

    const uint32_t sampled = rh_controller_input_sample(
        gpio_levels, config->gpio_button_mask, config->active_low_mask,
        raw_x, raw_y, config->calibration);
    result.held = rh_controller_debounce_update(
        &state->debounce, sampled, config->debounce_threshold);

    const rh_controller_poll_result_t edges =
        rh_controller_poll_update(&state->polling, result.held);
    result.pressed = edges.pressed;
    result.released = edges.released;

    result.repeat = rh_controller_repeat_update(
        &state->repeat, result.held & config->repeat_mask,
        config->repeat_initial_delay, config->repeat_interval);
    result.actions = (result.pressed & ~config->repeat_mask) | result.repeat;
    return result;
}

int rh_controller_runtime_scan_matrix(
    rh_controller_runtime_state_t *state,
    const rh_controller_runtime_config_t *config,
    const rh_button_matrix_io_t *matrix_io,
    int raw_x, int raw_y,
    rh_controller_runtime_result_t *result)
{
    if (!state || !config || !matrix_io || !result) return -1;
    uint16_t matrix_pressed = 0;
    const int scan_result = rh_button_matrix_scan(matrix_io, &matrix_pressed);
    if (scan_result != 0) return scan_result;
    const uint32_t buttons = rh_button_matrix_to_buttons(matrix_pressed);
    *result = rh_controller_runtime_update(state, config, buttons, raw_x, raw_y);
    return 0;
}
