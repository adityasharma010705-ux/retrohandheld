#include "launcher.h"

static const char *const labels[RH_LAUNCHER_MENU_COUNT] = {
    "Play", "Games Library", "Settings", "About"
};

static const char *const page_titles[RH_LAUNCHER_MENU_COUNT] = {
    "RetroHandheld", "Games Library", "Settings", "About"
};

static const char *const page_messages[RH_LAUNCHER_MENU_COUNT] = {
    "",
    "No games found. Add supported ROMs to the /ROMS folder on your microSD card.",
    "Settings will be available here.",
    "RetroHandheld\nESP32-S3 retro gaming console"
};

void rh_launcher_init(rh_launcher_state_t *state)
{
    if (!state) return;
    state->selected = RH_LAUNCHER_HOME;
    state->active = RH_LAUNCHER_HOME;
}

void rh_launcher_input(rh_launcher_state_t *state, rh_launcher_input_t input)
{
    if (!state) return;
    switch (input) {
    case RH_LAUNCHER_INPUT_UP:
        state->selected = state->selected == 0
            ? RH_LAUNCHER_MENU_COUNT - 1 : state->selected - 1;
        break;
    case RH_LAUNCHER_INPUT_DOWN:
        state->selected = (state->selected + 1) % RH_LAUNCHER_MENU_COUNT;
        break;
    case RH_LAUNCHER_INPUT_SELECT:
        state->active = state->selected;
        break;
    case RH_LAUNCHER_INPUT_BACK:
        state->active = RH_LAUNCHER_HOME;
        state->selected = RH_LAUNCHER_HOME;
        break;
    }
}

const char *rh_launcher_menu_label(rh_launcher_menu_t item)
{
    if (item < 0 || item >= RH_LAUNCHER_MENU_COUNT) return "Unknown";
    return labels[item];
}

void rh_launcher_get_view(const rh_launcher_state_t *state, rh_launcher_view_t *view)
{
    if (!state || !view) return;

    view->title = page_titles[state->active];
    view->footer = state->active == RH_LAUNCHER_HOME
        ? "A: Open  B: Back" : "B: Back";
    view->message = page_messages[state->active];
    view->selected = state->selected;
    view->is_home = state->active == RH_LAUNCHER_HOME;

    if (view->is_home) {
        view->item_count = RH_LAUNCHER_MENU_COUNT;
        for (size_t i = 0; i < RH_LAUNCHER_MENU_COUNT; ++i) {
            view->items[i] = labels[i];
        }
    } else {
        view->item_count = 0;
    }
}
