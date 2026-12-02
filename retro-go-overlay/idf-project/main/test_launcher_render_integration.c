#include <assert.h>
#include <string.h>
#include "launcher.h"
#include "launcher_controller.h"
#include "ui_renderer.h"

typedef struct {
    int fills;
    int rects;
    int texts;
    const char *last_text;
    int saw_selected_color;
} fake_display_t;

static void fill(void *ctx, uint16_t color)
{
    (void)color;
    ((fake_display_t *)ctx)->fills++;
}

static void rect(void *ctx, int x, int y, int w, int h, uint16_t color)
{
    (void)x; (void)y; (void)w; (void)h;
    fake_display_t *display = ctx;
    display->rects++;
    if (color == RH_UI_COLOR_SELECTED) display->saw_selected_color = 1;
}

static void draw_text(void *ctx, int x, int y, const char *value,
                      uint16_t color, uint8_t scale)
{
    (void)x; (void)y; (void)color; (void)scale;
    fake_display_t *display = ctx;
    display->texts++;
    display->last_text = value;
}

int main(void)
{
    rh_launcher_state_t launcher;
    rh_launcher_view_t view;
    fake_display_t display = {0};
    rh_ui_draw_ops_t ops = {&display, fill, rect, draw_text};
    rh_controller_runtime_result_t input = {0};

    rh_launcher_init(&launcher);
    assert(rh_launcher_scan_rom_directory(&launcher, "/missing-test-roms") == 0);
    input.actions = RH_BUTTON_DOWN;
    assert(rh_launcher_controller_apply(&launcher, &input) == 1);
    rh_launcher_get_view(&launcher, &view);
    assert(view.is_home && view.selected == RH_LAUNCHER_GAMES);
    assert(rh_ui_render(&view, &ops, 480, 320) == 0);
    assert(display.fills == 1 && display.rects >= 2 && display.texts >= 5);
    assert(display.saw_selected_color);
    assert(strcmp(display.last_text, "About") == 0);

    input.actions = RH_BUTTON_A;
    assert(rh_launcher_controller_apply(&launcher, &input) == 1);
    rh_launcher_get_view(&launcher, &view);
    assert(!view.is_home && strcmp(view.title, "Games Library") == 0);
    assert(rh_ui_render(&view, &ops, 480, 320) == 0);
    assert(strstr(display.last_text, "/sdcard/roms") != NULL);

    rh_rom_entry_t roms[2] = {0};
    strcpy(roms[0].filename, "mario.nes");
    roms[0].system = RH_ROM_SYSTEM_NES;
    strcpy(roms[1].filename, "zelda.gb");
    roms[1].system = RH_ROM_SYSTEM_GB;
    rh_launcher_set_roms(&launcher, roms, 2);
    input.actions = RH_BUTTON_DOWN;
    assert(rh_launcher_controller_apply(&launcher, &input) == 1);
    rh_launcher_get_view(&launcher, &view);
    assert(view.is_games && view.item_count == 2 && view.selected_index == 1);
    assert(rh_ui_render(&view, &ops, 480, 320) == 0);
    assert(strcmp(display.last_text, "zelda.gb") == 0);
    assert(display.saw_selected_color);
    input.actions = RH_BUTTON_A;
    assert(rh_launcher_controller_apply(&launcher, &input) == 1);
    const rh_rom_entry_t *launch = rh_launcher_consume_launch_request(&launcher);
    assert(launch && strcmp(launch->filename, "zelda.gb") == 0);
    return 0;
}
