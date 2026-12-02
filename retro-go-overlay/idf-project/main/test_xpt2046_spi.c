#include "xpt2046_spi.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    unsigned calls;
    uint16_t values[3][4];
    int fail_at;
} fake_t;

static int fake_read(void *ctx, uint8_t command, uint16_t *sample)
{
    fake_t *f = ctx;
    static const uint8_t expected[4] = {
        RH_XPT2046_CMD_X, RH_XPT2046_CMD_Y,
        RH_XPT2046_CMD_Z1, RH_XPT2046_CMD_Z2
    };
    const unsigned call = f->calls++;
    assert(call < 12);
    assert(command == expected[call % 4]);
    if ((int)call == f->fail_at)
        return -1;
    *sample = f->values[call / 4][call % 4];
    return 0;
}

int main(void)
{
    fake_t f = {
        .calls = 0,
        .values = {
            {2000, 3000, 100, 200},
            {2100, 3100, 300, 100}, /* One pressure outlier: not touched. */
            {2050, 3050, 110, 190}
        },
        .fail_at = -1
    };
    rh_xpt2046_transport_t t = {&f, fake_read};
    rh_xpt2046_sample_t s;
    assert(rh_xpt2046_read(&t, &s) == RH_XPT2046_OK);
    assert(s.raw_x == 2000 && s.raw_y == 3000 && s.touched);

    f.calls = 0;
    f.fail_at = 2; /* Fail during the first sample's Z1 conversion. */
    s.raw_x = 1234;
    s.raw_y = 2345;
    assert(rh_xpt2046_read(&t, &s) == RH_XPT2046_ERR_IO);
    assert(s.raw_x == 1234 && s.raw_y == 2345); /* No partial output update. */

    f.calls = 0;
    f.fail_at = -1;
    assert(rh_xpt2046_read_filtered(&t, &s, 3) == RH_XPT2046_OK);
    assert(s.raw_x == 2050 && s.raw_y == 3050);
    assert(s.z1 == 110 && s.z2 == 190);
    assert(s.touched); /* Two of three pressure samples report contact. */

    rh_xpt2046_calibration_t c = {1000, 3000, 1000, 3000, false, false, true};
    uint16_t x, y;
    assert(rh_xpt2046_map(&s, &c, 480, 320, &x, &y) == RH_XPT2046_OK);
    assert(x == 251 && y == 0);

    s.touched = false;
    assert(rh_xpt2046_map(&s, &c, 480, 320, &x, &y) == RH_XPT2046_ERR_RANGE);

    f.calls = 0;
    f.fail_at = 5; /* Fail during the second sample's Y conversion. */
    s.raw_x = 1234;
    s.raw_y = 2345;
    assert(rh_xpt2046_read_filtered(&t, &s, 3) == RH_XPT2046_ERR_IO);
    assert(s.raw_x == 1234 && s.raw_y == 2345); /* No partial output update. */

    puts("XPT2046 core and filtered-touch tests passed");
    return 0;
}
