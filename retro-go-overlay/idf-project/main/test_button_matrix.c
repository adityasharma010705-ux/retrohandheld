#include "button_matrix.h"
#include "input_mapper.h"
#include <assert.h>
#include <stdint.h>

typedef struct { uint8_t row; uint8_t rows_seen; int fail_drive; int fail_read; } fake_t;
static int drive(void *ctx, uint8_t row)
{
    fake_t *f = ctx; if (f->fail_drive) return -1;
    f->row = row; f->rows_seen |= (uint8_t)(1u << row); return 0;
}
static int read_cols(void *ctx, uint8_t *bits)
{
    fake_t *f = ctx; if (f->fail_read) return -1;
    static const uint8_t pattern[4] = {0x01, 0x02, 0x04, 0x08};
    *bits = pattern[f->row]; return 0;
}
int main(void)
{
    fake_t f = {0}; rh_button_matrix_io_t io = {&f, drive, read_cols};
    uint16_t pressed = 0;
    assert(rh_button_matrix_scan(&io, &pressed) == 0);
    assert(pressed == 0x8421);
    assert(rh_button_matrix_to_buttons(pressed) == (RH_BUTTON_UP | RH_BUTTON_B | RH_BUTTON_R1 | RH_BUTTON_SELECT));
    assert(rh_button_matrix_to_buttons(0x000F) == (RH_BUTTON_UP | RH_BUTTON_DOWN | RH_BUTTON_LEFT | RH_BUTTON_RIGHT));
    /* Every matrix position must map to its documented physical control. */
    static const uint32_t expected_keys[16] = {
        RH_BUTTON_UP, RH_BUTTON_DOWN, RH_BUTTON_LEFT, RH_BUTTON_RIGHT,
        RH_BUTTON_A, RH_BUTTON_B, RH_BUTTON_X, RH_BUTTON_Y,
        RH_BUTTON_L1, RH_BUTTON_L2, RH_BUTTON_R1, RH_BUTTON_R2,
        RH_BUTTON_L3, RH_BUTTON_R3, RH_BUTTON_START, RH_BUTTON_SELECT
    };
    for (unsigned i = 0; i < 16; ++i)
        assert(rh_button_matrix_to_buttons((uint16_t)(1u << i)) == expected_keys[i]);
    assert(f.rows_seen == 0x0F);
    f.fail_drive = 1; assert(rh_button_matrix_scan(&io, &pressed) == -2);
    f.fail_drive = 0; f.fail_read = 1;
    assert(rh_button_matrix_scan(&io, &pressed) == -3);
    assert(rh_button_matrix_scan(0, &pressed) == -1);
    return 0;
}
