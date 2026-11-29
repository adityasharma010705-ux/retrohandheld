#pragma once

#include <stdint.h>
#include "launcher.h"

typedef struct {
    void *context;
    void (*fill_screen)(void *context, uint16_t color);
    void (*fill_rect)(void *context, int x, int y, int width, int height, uint16_t color);
    void (*draw_text)(void *context, int x, int y, const char *text, uint16_t color, uint8_t scale);
} rh_ui_draw_ops_t;

/* RGB565 palette used by the renderer. */
enum {
    RH_UI_COLOR_BG = 0x0841,
    RH_UI_COLOR_PANEL = 0x18E3,
    RH_UI_COLOR_ACCENT = 0x07FF,
    RH_UI_COLOR_TEXT = 0xFFFF,
    RH_UI_COLOR_MUTED = 0xA514,
    RH_UI_COLOR_SELECTED = 0xFD20
};

/* Draws a view using caller-provided primitives. No display or GPIO is initialized here. */
int rh_ui_render(const rh_launcher_view_t *view, const rh_ui_draw_ops_t *ops,
                 int screen_width, int screen_height);
