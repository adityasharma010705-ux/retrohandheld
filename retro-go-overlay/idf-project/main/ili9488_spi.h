#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    void *context;
    int (*write_command)(void *context, uint8_t command, const uint8_t *data, size_t length);
    int (*delay_ms)(void *context, uint32_t milliseconds);
    int (*write_pixels)(void *context, const uint16_t *pixels, size_t count);
} rh_ili9488_transport_t;

typedef struct {
    rh_ili9488_transport_t transport;
    uint16_t width;
    uint16_t height;
    uint8_t madctl;
    uint32_t active_window_pixels;
    bool initialized;
} rh_ili9488_t;

enum {
    RH_ILI9488_OK = 0,
    RH_ILI9488_ERR_ARGUMENT = -1,
    RH_ILI9488_ERR_IO = -2,
    RH_ILI9488_ERR_STATE = -3
};

/* Minimal, experimental ILI9488 command setup. Panel-specific tuning is not verified. */
int rh_ili9488_init(rh_ili9488_t *display, const rh_ili9488_transport_t *transport,
                    uint16_t width, uint16_t height, uint8_t madctl);
/* Toggle panel color inversion (ILI9488 INVON 0x21 / INVOFF 0x20). */
int rh_ili9488_set_inversion(rh_ili9488_t *display, bool enabled);
int rh_ili9488_set_window(rh_ili9488_t *display, uint16_t x, uint16_t y,
                          uint16_t width, uint16_t height);
int rh_ili9488_write_pixels(rh_ili9488_t *display, const uint16_t *pixels, size_t count);
/* Convert a high-byte-first RGB565 byte stream to ILI9488 SPI RGB666 (3 bytes/pixel). */
void rh_ili9488_rgb565_be_to_rgb666(const uint8_t *source, uint8_t *destination, size_t count);
