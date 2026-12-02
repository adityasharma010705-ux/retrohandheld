#pragma once
#include <stdint.h>
#include "xpt2046_spi.h"

/* Screen-space virtual controls: left 2/3 is a four-way virtual stick;
 * right 1/3 is A (upper half) and B (lower half). */
uint32_t rh_touch_controls_to_buttons(const rh_xpt2046_sample_t *sample,
                                      const rh_xpt2046_calibration_t *calibration,
                                      uint16_t screen_width,
                                      uint16_t screen_height);
