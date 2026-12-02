#include "touch_controls.h"
#include "input_mapper.h"

#include <stdlib.h>

uint32_t rh_touch_controls_to_buttons(const rh_xpt2046_sample_t *sample,
                                      const rh_xpt2046_calibration_t *calibration,
                                      uint16_t screen_width,
                                      uint16_t screen_height)
{
    if (!sample || !calibration || !sample->touched ||
        screen_width < 3 || screen_height < 3)
        return 0;

    uint16_t x = 0, y = 0;
    if (rh_xpt2046_map(sample, calibration, screen_width, screen_height,
                       &x, &y) != RH_XPT2046_OK)
        return 0;

    if (x >= (uint16_t)((uint32_t)screen_width * 2u / 3u))
        return y < screen_height / 2u ? RH_BUTTON_A : RH_BUTTON_B;

    /* Treat the left two-thirds as a virtual stick with its neutral point
     * at one-third screen width. A small center dead-zone avoids stray taps. */
    const int32_t dx = (int32_t)x - (int32_t)screen_width / 3;
    const int32_t dy = (int32_t)y - (int32_t)screen_height / 2;
    const int32_t ax = abs(dx) * (int32_t)screen_height;
    const int32_t ay = abs(dy) * (int32_t)screen_width;
    const int32_t deadzone = (int32_t)screen_width * (int32_t)screen_height / 16;

    if (ax < deadzone && ay < deadzone)
        return 0;
    if (ax >= ay)
        return dx < 0 ? RH_BUTTON_LEFT : RH_BUTTON_RIGHT;
    return dy < 0 ? RH_BUTTON_UP : RH_BUTTON_DOWN;
}
