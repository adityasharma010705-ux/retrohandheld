#include <assert.h>
#include <stdint.h>
#include "touch_controls.h"
#include "input_mapper.h"

static rh_xpt2046_calibration_t calibration = {
    .x_min = 0, .x_max = 4095, .y_min = 0, .y_max = 4095,
    .swap_xy = false, .invert_x = false, .invert_y = false
};
static rh_xpt2046_sample_t sample_at(uint16_t x, uint16_t y)
{
    rh_xpt2046_sample_t s = {.raw_x=x,.raw_y=y,.z1=100,.z2=200,.touched=true};
    return s;
}
int main(void)
{
    rh_xpt2046_sample_t s = sample_at(900, 2048);
    assert(rh_touch_controls_to_buttons(&s,&calibration,480,320)==RH_BUTTON_LEFT);
    s = sample_at(1900, 2048);
    assert(rh_touch_controls_to_buttons(&s,&calibration,480,320)==RH_BUTTON_RIGHT);
    s = sample_at(1600, 300);
    assert(rh_touch_controls_to_buttons(&s,&calibration,480,320)==RH_BUTTON_UP);
    s = sample_at(1600, 3800);
    assert(rh_touch_controls_to_buttons(&s,&calibration,480,320)==RH_BUTTON_DOWN);
    s = sample_at(3900, 500);
    assert(rh_touch_controls_to_buttons(&s,&calibration,480,320)==RH_BUTTON_A);
    s = sample_at(3900, 3500);
    assert(rh_touch_controls_to_buttons(&s,&calibration,480,320)==RH_BUTTON_B);
    s.touched=false;
    assert(rh_touch_controls_to_buttons(&s,&calibration,480,320)==0);
    return 0;
}
