#include <assert.h>
#include <string.h>
#include "ui_renderer.h"

typedef struct { int fills, rects, texts; const char *last_text; } fake_display_t;
static void fill(void *ctx, uint16_t color) { (void)color; ((fake_display_t *)ctx)->fills++; }
static void rect(void *ctx, int x, int y, int w, int h, uint16_t color)
{ (void)x; (void)y; (void)w; (void)h; (void)color; ((fake_display_t *)ctx)->rects++; }
static void text(void *ctx, int x, int y, const char *str, uint16_t color, uint8_t scale)
{ (void)x; (void)y; (void)color; (void)scale; fake_display_t *d=ctx; d->texts++; d->last_text=str; }

int main(void)
{
    rh_launcher_state_t state;
    rh_launcher_view_t view;
    fake_display_t display = {0};
    rh_ui_draw_ops_t ops = {&display, fill, rect, text};
    rh_launcher_init(&state);
    rh_launcher_get_view(&state, &view);
    assert(rh_ui_render(&view, &ops, 480, 320) == 0);
    assert(display.fills == 1 && display.rects >= 2 && display.texts >= 5);
    assert(strcmp(display.last_text, "About") == 0);
    assert(rh_ui_render(&view, &ops, 0, 320) == -2);
    assert(rh_ui_render(NULL, &ops, 480, 320) == -1);
    rh_ui_draw_ops_t bad_ops = {0};
    assert(rh_ui_render(&view, &bad_ops, 480, 320) == -1);
    return 0;
}
