#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    void *context;
    /* Exchange one 8-bit command and return the 12-bit ADC sample. */
    int (*read_channel)(void *context, uint8_t command, uint16_t *sample);
} rh_xpt2046_transport_t;

typedef struct {
    uint16_t x_min, x_max, y_min, y_max;
    bool swap_xy;
    bool invert_x, invert_y;
} rh_xpt2046_calibration_t;

typedef struct {
    uint16_t raw_x, raw_y, z1, z2;
    bool touched;
} rh_xpt2046_sample_t;

enum {
    RH_XPT2046_OK = 0,
    RH_XPT2046_ERR_ARGUMENT = -1,
    RH_XPT2046_ERR_IO = -2,
    RH_XPT2046_ERR_RANGE = -3
};

/* XPT2046 12-bit SPI ADC commands. */
enum {
    RH_XPT2046_CMD_Y  = 0x90,
    RH_XPT2046_CMD_Z1 = 0xB0,
    RH_XPT2046_CMD_Z2 = 0xC0,
    RH_XPT2046_CMD_X  = 0xD0
};

int rh_xpt2046_read(const rh_xpt2046_transport_t *transport,
                    rh_xpt2046_sample_t *sample);
int rh_xpt2046_read_filtered(const rh_xpt2046_transport_t *transport,
                             rh_xpt2046_sample_t *sample, unsigned samples);
int rh_xpt2046_map(const rh_xpt2046_sample_t *sample,
                   const rh_xpt2046_calibration_t *calibration,
                   uint16_t width, uint16_t height,
                   uint16_t *screen_x, uint16_t *screen_y);

#ifdef __cplusplus
}
#endif
