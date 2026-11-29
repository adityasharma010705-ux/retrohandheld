#include <assert.h>
#include "controller_runtime.h"
#include "input_mapper.h"

int main(void)
{
    const rh_joystick_calibration_t calibration = {
        .x_center = 2048, .y_center = 2048, .deadzone = 300,
        .invert_x = 0, .invert_y = 0
    };
    const rh_controller_runtime_config_t config = {
        .gpio_button_mask = RH_BUTTON_A,
        .active_low_mask = 0,
        .calibration = &calibration,
        .debounce_threshold = 2,
        .repeat_mask = RH_BUTTON_RIGHT,
        .repeat_initial_delay = 2,
        .repeat_interval = 2
    };
    rh_controller_runtime_state_t state;
    rh_controller_runtime_init(&state);

    /* First sample is a debounce candidate, not yet a press. */
    rh_controller_runtime_result_t r =
        rh_controller_runtime_update(&state, &config, RH_BUTTON_A, 4095, 2048);
    assert(r.held == 0 && r.actions == 0);

    /* Second matching sample stabilizes A + RIGHT and emits initial actions. */
    r = rh_controller_runtime_update(&state, &config, RH_BUTTON_A, 4095, 2048);
    assert(r.held == (RH_BUTTON_A | RH_BUTTON_RIGHT));
    assert(r.pressed == (RH_BUTTON_A | RH_BUTTON_RIGHT));
    assert(r.released == 0);
    assert(r.repeat == RH_BUTTON_RIGHT);
    assert(r.actions == (RH_BUTTON_A | RH_BUTTON_RIGHT));

    /* Held input does not retrigger a one-shot A action. */
    r = rh_controller_runtime_update(&state, &config, RH_BUTTON_A, 4095, 2048);
    assert(r.actions == 0 && r.pressed == 0);

    /* Direction repeats at the configured poll-cycle interval. */
    r = rh_controller_runtime_update(&state, &config, RH_BUTTON_A, 4095, 2048);
    assert(r.repeat == RH_BUTTON_RIGHT && r.actions == RH_BUTTON_RIGHT);

    /* Two released samples clear the debounced state and report release edges. */
    r = rh_controller_runtime_update(&state, &config, 0, 2048, 2048);
    assert(r.held == (RH_BUTTON_A | RH_BUTTON_RIGHT));
    r = rh_controller_runtime_update(&state, &config, 0, 2048, 2048);
    assert(r.held == 0);
    assert(r.released == (RH_BUTTON_A | RH_BUTTON_RIGHT));
    assert(r.actions == 0);

    /* Null state/config are safe no-op calls. */
    r = rh_controller_runtime_update(0, &config, 0, 2048, 2048);
    assert(r.held == 0 && r.actions == 0);
    r = rh_controller_runtime_update(&state, 0, 0, 2048, 2048);
    assert(r.held == 0 && r.actions == 0);
    return 0;
}
