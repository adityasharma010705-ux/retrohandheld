#include "touch_launcher.h"

#include <stddef.h>

#define RH_TOUCH_HEADER_HEIGHT 42
#define RH_TOUCH_FOOTER_HEIGHT 24

void rh_touch_launcher_init(rh_touch_launcher_state_t *state)
{
    if (state) state->was_touched = 0;
}

static void select_menu_item(rh_launcher_state_t *launcher, size_t target)
{
    while ((size_t)launcher->selected < target)
        rh_launcher_input(launcher, RH_LAUNCHER_INPUT_DOWN);
    while ((size_t)launcher->selected > target)
        rh_launcher_input(launcher, RH_LAUNCHER_INPUT_UP);
    rh_launcher_input(launcher, RH_LAUNCHER_INPUT_SELECT);
}

int rh_touch_launcher_update(rh_touch_launcher_state_t *state,
                             rh_launcher_state_t *launcher,
                             const rh_xpt2046_sample_t *sample,
                             const rh_xpt2046_calibration_t *calibration,
                             uint16_t screen_width, uint16_t screen_height)
{
    if (!state || !launcher || !sample || !calibration ||
        screen_width == 0 ||
        screen_height <= RH_TOUCH_HEADER_HEIGHT + RH_TOUCH_FOOTER_HEIGHT)
        return 0;

    if (!sample->touched) {
        state->was_touched = 0;
        return 0;
    }
    if (state->was_touched)
        return 0;
    state->was_touched = 1;

    uint16_t x = 0, y = 0;
    if (rh_xpt2046_map(sample, calibration, screen_width, screen_height,
                       &x, &y) != RH_XPT2046_OK)
        return 0;

    const uint16_t content_top = RH_TOUCH_HEADER_HEIGHT;
    const uint16_t content_height =
        screen_height - RH_TOUCH_HEADER_HEIGHT - RH_TOUCH_FOOTER_HEIGHT;

    if (launcher->active != RH_LAUNCHER_HOME) {
        if (y >= screen_height - RH_TOUCH_FOOTER_HEIGHT) {
            rh_launcher_input(launcher, RH_LAUNCHER_INPUT_BACK);
            return 1;
        }
        if (launcher->active == RH_LAUNCHER_GAMES &&
            y >= content_top && y < content_top + content_height) {
            rh_launcher_view_t view;
            rh_launcher_get_view(launcher, &view);
            if (view.item_count == 0) return 0;

            const size_t row = ((size_t)(y - content_top) *
                                view.item_count) / content_height;
            if (row >= view.item_count) return 0;
            const size_t start = launcher->selected_rom - view.selected_index;
            const size_t target = start + row;
            if (!rh_launcher_select_rom(launcher, target)) return 0;
            rh_launcher_input(launcher, RH_LAUNCHER_INPUT_SELECT);
            return 1;
        }
        return 0;
    }

    (void)x; /* Home rows span the screen width. */
    if (y < content_top || y >= content_top + content_height)
        return 0;

    const size_t row = ((size_t)(y - content_top) *
                        RH_LAUNCHER_MENU_COUNT) / content_height;
    if (row >= RH_LAUNCHER_MENU_COUNT)
        return 0;

    select_menu_item(launcher, row);
    return 1;
}
