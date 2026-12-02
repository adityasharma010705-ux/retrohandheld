#include "launcher.h"

static const char *const labels[RH_LAUNCHER_MENU_COUNT] = {
    "Play", "Games Library", "Settings", "About"
};

static const char *const page_titles[RH_LAUNCHER_MENU_COUNT] = {
    "RetroHandheld", "Games Library", "Settings", "About"
};

static const char *const page_messages[RH_LAUNCHER_MENU_COUNT] = {
    "",
    "No games found. Add supported ROMs to /sdcard/roms on your microSD card.",
    "Settings will be available here.",
    "ESP32-S3 retro gaming console"
};

void rh_launcher_init(rh_launcher_state_t *state)
{
    if (!state) return;
    state->selected = RH_LAUNCHER_HOME;
    state->active = RH_LAUNCHER_HOME;
    state->roms = NULL;
    state->rom_count = 0;
    state->selected_rom = 0;
    state->launch_requested = 0;
    state->launch_index = 0;
}

void rh_launcher_input(rh_launcher_state_t *state, rh_launcher_input_t input)
{
    if (!state) return;
    if (state->active == RH_LAUNCHER_GAMES) {
        if (input == RH_LAUNCHER_INPUT_BACK) {
            state->active = RH_LAUNCHER_HOME;
            state->selected = RH_LAUNCHER_HOME;
            state->launch_requested = 0;
        } else if (state->rom_count > 0 && input == RH_LAUNCHER_INPUT_UP) {
            state->selected_rom = state->selected_rom == 0 ? state->rom_count - 1 : state->selected_rom - 1;
        } else if (state->rom_count > 0 && input == RH_LAUNCHER_INPUT_DOWN) {
            state->selected_rom = (state->selected_rom + 1) % state->rom_count;
        } else if (state->rom_count > 0 && input == RH_LAUNCHER_INPUT_SELECT) {
            state->launch_requested = 1;
            state->launch_index = state->selected_rom;
        }
        return;
    }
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

void rh_launcher_set_roms(rh_launcher_state_t *state,
                          const rh_rom_entry_t *entries, size_t count)
{
    if (!state) return;
    if (!entries) count = 0;
    if (count > RH_LAUNCHER_MAX_ROMS) count = RH_LAUNCHER_MAX_ROMS;
    state->roms = count ? entries : NULL;
    state->rom_count = count;
    state->launch_requested = 0;
    state->launch_index = 0;
    if (state->selected_rom >= count) state->selected_rom = count ? count - 1 : 0;
}

int rh_launcher_select_rom(rh_launcher_state_t *state, size_t index)
{
    if (!state || state->active != RH_LAUNCHER_GAMES || index >= state->rom_count)
        return 0;
    state->selected_rom = index;
    state->launch_requested = 0;
    state->launch_index = 0;
    return 1;
}

const rh_rom_entry_t *rh_launcher_consume_launch_request(rh_launcher_state_t *state)
{
    if (!state || !state->launch_requested) return NULL;
    state->launch_requested = 0;
    if (!state->roms || state->launch_index >= state->rom_count) return NULL;
    return &state->roms[state->launch_index];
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
        ? "A: Open  B: Back"
        : (state->active == RH_LAUNCHER_GAMES && state->rom_count > 0
            ? "A: Launch  B: Back" : "B: Back");
    view->message = page_messages[state->active];
    view->selected = state->selected;
    view->selected_index = state->selected;
    view->is_home = state->active == RH_LAUNCHER_HOME;
    view->is_games = state->active == RH_LAUNCHER_GAMES;

    if (view->is_home) {
        view->item_count = RH_LAUNCHER_MENU_COUNT;
        for (size_t i = 0; i < RH_LAUNCHER_MENU_COUNT; ++i) {
            view->items[i] = labels[i];
        }
    } else if (view->is_games && state->rom_count > 0) {
        const size_t visible = RH_LAUNCHER_VIEW_ITEM_COUNT;
        const size_t start = state->selected_rom >= visible
            ? state->selected_rom - visible + 1 : 0;
        view->item_count = state->rom_count - start;
        if (view->item_count > visible) view->item_count = visible;
        view->selected_index = state->selected_rom - start;
        for (size_t i = 0; i < view->item_count; ++i) {
            view->items[i] = state->roms[start + i].filename;
        }
        view->message = "Select a game";
    } else {
        view->item_count = 0;
    }
}
