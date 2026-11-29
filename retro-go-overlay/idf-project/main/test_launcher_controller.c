#include <assert.h>
#include "input_mapper.h"
#include "launcher_controller.h"

int main(void)
{
    rh_launcher_state_t launcher;
    rh_launcher_init(&launcher);
    rh_controller_runtime_result_t input = {0};

    /* No action leaves the menu untouched. */
    assert(rh_launcher_controller_apply(&launcher, &input) == 0);
    assert(launcher.selected == RH_LAUNCHER_HOME);

    /* Direction action moves selection; repeat pulses use the same path. */
    input.actions = RH_BUTTON_DOWN;
    assert(rh_launcher_controller_apply(&launcher, &input) == 1);
    assert(launcher.selected == RH_LAUNCHER_GAMES);
    assert(rh_launcher_controller_apply(&launcher, &input) == 1);
    assert(launcher.selected == RH_LAUNCHER_SETTINGS);

    /* A opens the selected page and B returns home. */
    input.actions = RH_BUTTON_A;
    assert(rh_launcher_controller_apply(&launcher, &input) == 1);
    assert(launcher.active == RH_LAUNCHER_SETTINGS);
    input.actions = RH_BUTTON_B;
    assert(rh_launcher_controller_apply(&launcher, &input) == 1);
    assert(launcher.active == RH_LAUNCHER_HOME);
    assert(launcher.selected == RH_LAUNCHER_HOME);

    /* Null arguments are safe. */
    assert(rh_launcher_controller_apply(0, &input) == 0);
    assert(rh_launcher_controller_apply(&launcher, 0) == 0);
    return 0;
}
