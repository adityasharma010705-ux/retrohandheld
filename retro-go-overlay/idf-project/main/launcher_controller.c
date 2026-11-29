#include "launcher_controller.h"
#include "input_mapper.h"

int rh_launcher_controller_apply(rh_launcher_state_t *launcher,
                                 const rh_controller_runtime_result_t *input)
{
    if (launcher == 0 || input == 0) return 0;
    rh_launcher_input_t action;
    if (rh_input_map_edges(input->actions, &action) != 1) return 0;
    rh_launcher_input(launcher, action);
    return 1;
}
