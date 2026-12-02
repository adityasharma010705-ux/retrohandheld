#include "controller_runtime.h"

int rh_controller_runtime_scan_dual(
    rh_controller_runtime_state_t *state,
    const rh_controller_runtime_config_t *config,
    const rh_button_matrix_io_t *matrix_io,
    const int raw_axes[4],
    const rh_joystick_calibration_t *left_calibration,
    const rh_joystick_calibration_t *right_calibration,
    rh_controller_dual_result_t *result)
{
    if (!state || !config || !matrix_io || !raw_axes ||
        !left_calibration || !right_calibration || !result) return -1;

    *result = (rh_controller_dual_result_t){0};
    uint16_t matrix_pressed = 0;
    const int scan_result = rh_button_matrix_scan(matrix_io, &matrix_pressed);
    if (scan_result != 0) return scan_result;

    rh_controller_runtime_config_t dual_config = *config;
    dual_config.calibration = left_calibration;
    const uint32_t buttons = rh_button_matrix_to_buttons(matrix_pressed);
    result->controller = rh_controller_runtime_update(
        state, &dual_config, buttons, raw_axes[0], raw_axes[1]);

    return rh_joystick_axes_from_raw(raw_axes, left_calibration,
                                    right_calibration, &result->sticks);
}
