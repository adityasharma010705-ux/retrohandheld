#pragma once

#include <stdint.h>
#include "launcher.h"
#include "xpt2046_spi.h"

typedef struct {
    uint8_t was_touched;
} rh_touch_launcher_state_t;

void rh_touch_launcher_init(rh_touch_launcher_state_t *state);

/* Apply a touch tap to the 480x320 launcher layout.
 * Home rows select/open a menu item. Games rows select and request launch of a
 * ROM; tapping a sub-page footer returns Home. A held finger generates one action
 * until released.
 * Returns 1 when a launcher action was applied, 0 otherwise.
 */
int rh_touch_launcher_update(rh_touch_launcher_state_t *state,
                             rh_launcher_state_t *launcher,
                             const rh_xpt2046_sample_t *sample,
                             const rh_xpt2046_calibration_t *calibration,
                             uint16_t screen_width, uint16_t screen_height);
