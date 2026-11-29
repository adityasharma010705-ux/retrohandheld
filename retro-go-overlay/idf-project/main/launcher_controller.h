#pragma once
#include "controller_runtime.h"
#include "launcher.h"

/* Applies controller runtime action pulses to the launcher state.
 * Returns 1 when a launcher action was applied, 0 when no mapped action exists.
 */
int rh_launcher_controller_apply(rh_launcher_state_t *launcher,
                                 const rh_controller_runtime_result_t *input);
