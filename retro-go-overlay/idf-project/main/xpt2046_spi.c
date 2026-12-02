#include "xpt2046_spi.h"

static int read_one(const rh_xpt2046_transport_t *t, uint8_t command, uint16_t *v)
{
    if (t->read_channel(t->context, command, v) != 0) return RH_XPT2046_ERR_IO;
    *v &= 0x0FFFu;
    return RH_XPT2046_OK;
}

int rh_xpt2046_read(const rh_xpt2046_transport_t *t, rh_xpt2046_sample_t *s)
{
    if (!t || !t->read_channel || !s) return RH_XPT2046_ERR_ARGUMENT;
    if (read_one(t, RH_XPT2046_CMD_X, &s->raw_x) ||
        read_one(t, RH_XPT2046_CMD_Y, &s->raw_y) ||
        read_one(t, RH_XPT2046_CMD_Z1, &s->z1) ||
        read_one(t, RH_XPT2046_CMD_Z2, &s->z2)) return RH_XPT2046_ERR_IO;
    /* A simple pressure heuristic; threshold must be tuned for the panel. */
    s->touched = s->z1 != 0 && s->z2 > s->z1;
    return RH_XPT2046_OK;
}

static void sort_u16(uint16_t *v, unsigned n)
{
    for (unsigned i = 1; i < n; ++i) {
        uint16_t x = v[i];
        unsigned j = i;
        while (j && v[j - 1] > x) { v[j] = v[j - 1]; --j; }
        v[j] = x;
    }
}

int rh_xpt2046_read_filtered(const rh_xpt2046_transport_t *t,
                             rh_xpt2046_sample_t *s, unsigned n)
{
    if (!t || !t->read_channel || !s || n == 0 || n > 9 /* replaced below */)
        return RH_XPT2046_ERR_ARGUMENT;
    uint16_t xs[9 ], ys[9 ];
    rh_xpt2046_sample_t last = {0};
    for (unsigned i = 0; i < n; ++i) {
        if (rh_xpt2046_read(t, &last) != RH_XPT2046_OK) return RH_XPT2046_ERR_IO;
        xs[i] = last.raw_x; ys[i] = last.raw_y;
    }
    sort_u16(xs, n); sort_u16(ys, n);
    *s = last;
    s->raw_x = xs[n / 2]; s->raw_y = ys[n / 2];
    return RH_XPT2046_OK;
}

static uint16_t scale_axis(uint16_t value, uint16_t low, uint16_t high,
                           uint16_t extent, bool invert)
{
    if (value < low) value = low;
    if (value > high) value = high;
    uint32_t span = (uint32_t)high - low;
    uint32_t pos = ((uint32_t)value - low) * (extent - 1u) / span;
    if (invert) pos = (extent - 1u) - pos;
    return (uint16_t)pos;
}

int rh_xpt2046_map(const rh_xpt2046_sample_t *s,
                   const rh_xpt2046_calibration_t *c,
                   uint16_t width, uint16_t height,
                   uint16_t *sx, uint16_t *sy)
{
    if (!s || !c || !sx || !sy || !width || !height ||
        c->x_max <= c->x_min || c->y_max <= c->y_min)
        return RH_XPT2046_ERR_ARGUMENT;
    if (!s->touched) return RH_XPT2046_ERR_RANGE;
    uint16_t x = c->swap_xy ? s->raw_y : s->raw_x;
    uint16_t y = c->swap_xy ? s->raw_x : s->raw_y;
    *sx = scale_axis(x, c->x_min, c->x_max, width, c->invert_x);
    *sy = scale_axis(y, c->y_min, c->y_max, height, c->invert_y);
    return RH_XPT2046_OK;
}
