#pragma once
#include <stdint.h>

/* Pure polling state helper: compares current and previous controller snapshots.
 * Emits rising-edge pressed bits and falling-edge released bits. */
typedef struct {
    uint32_t previous;
} rh_controller_poll_state_t;

typedef struct {
    uint32_t held;
    uint32_t pressed;
    uint32_t released;
} rh_controller_poll_result_t;

void rh_controller_poll_init(rh_controller_poll_state_t *state);
rh_controller_poll_result_t rh_controller_poll_update(rh_controller_poll_state_t *state,
                                                     uint32_t current);
