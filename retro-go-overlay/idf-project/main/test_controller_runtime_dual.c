#include <assert.h>
#include <stdint.h>

#include "controller_runtime.h"
#include "input_mapper.h"

typedef struct {
    uint8_t active_row;
    uint16_t pressed;
} fake_matrix_t;

static int fake_drive_row(void *context, uint8_t row)
{
    fake_matrix_t *matrix = context;
    matrix->active_row = row;
    return 0;
}

static int fake_read_columns(void *context, uint8_t *bits)
{
    fake_matrix_t *matrix = context;
    *bits = (uint8_t)((matrix->pressed >> (matrix->active_row * 4u)) & 0x0Fu);
    return 0;
}

int main(void)
{
    fake_matrix_t matrix = {.active_row = 0, .pressed = (uint16_t)(1u << 4)};
    rh_button_matrix_io_t io = {
        .context = &matrix,
        .drive_row = fake_drive_row,
        .read_columns = fake_read_columns,
    };
    rh_controller_runtime_state_t state;
    rh_controller_runtime_init(&state);

    const rh_controller_runtime_config_t config = {
        .gpio_button_mask = 0xFFFFu,
        .active_low_mask = 0,
        .calibration = NULL,
        .debounce_threshold = 1,
        .repeat_mask = 0,
        .repeat_initial_delay = 0,
        .repeat_interval = 0,
    };
    /* Distinct centers/dead-zones prove that each stick uses its own profile. */
    const rh_joystick_calibration_t left = {2000, 2100, 120, 0, 0};
    const rh_joystick_calibration_t right = {1000, 1800, 300, 1, 1};
    const int raw_axes[4] = {4095, 2100, 1000, 1800};
    rh_controller_dual_result_t result = {0};

    assert(rh_controller_runtime_scan_dual(&state, &config, &io, raw_axes,
                                           &left, &right, &result) == 0);
    assert((result.controller.held & RH_BUTTON_A) != 0);
    assert((result.controller.held & RH_BUTTON_RIGHT) != 0);
    assert(result.sticks.left_x == 32767);
    assert(result.sticks.right_x == -32767);
    assert(result.sticks.left_y == 0 && result.sticks.right_y == 0);
    assert(rh_controller_runtime_scan_dual(NULL, &config, &io, raw_axes,
                                           &left, &right, &result) == -1);
    return 0;
}
