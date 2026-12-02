#include "xpt2046_spi.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct { unsigned calls; uint16_t values[4]; int fail; } fake_t;
static int fake_read(void *ctx, uint8_t command, uint16_t *sample)
{
    fake_t *f = ctx;
    if (f->fail) return -1;
    unsigned i = f->calls++;
    assert(i < 4);
    static const uint8_t expected[4] = {RH_XPT2046_CMD_X, RH_XPT2046_CMD_Y,
                                        RH_XPT2046_CMD_Z1, RH_XPT2046_CMD_Z2};
    assert(command == expected[i]);
    *sample = f->values[i];
    return 0;
}
int main(void)
{
    fake_t f = {0, {2000, 3000, 100, 200}, 0};
    rh_xpt2046_transport_t t = {&f, fake_read};
    rh_xpt2046_sample_t s;
    assert(rh_xpt2046_read(&t, &s) == RH_XPT2046_OK);
    assert(s.raw_x == 2000 && s.raw_y == 3000 && s.touched);
    rh_xpt2046_calibration_t c = {1000, 3000, 1000, 3000, false, false, true};
    uint16_t x, y;
    assert(rh_xpt2046_map(&s, &c, 480, 320, &x, &y) == RH_XPT2046_OK);
    assert(x == 239 && y == 0);
    s.touched = false;
    assert(rh_xpt2046_map(&s, &c, 480, 320, &x, &y) == RH_XPT2046_ERR_RANGE);
    puts("XPT2046 core tests passed");
    return 0;
}
