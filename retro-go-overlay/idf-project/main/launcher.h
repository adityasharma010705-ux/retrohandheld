#pragma once

#include <stddef.h>

typedef enum {
    RH_LAUNCHER_HOME = 0,
    RH_LAUNCHER_GAMES,
    RH_LAUNCHER_SETTINGS,
    RH_LAUNCHER_ABOUT,
    RH_LAUNCHER_MENU_COUNT
} rh_launcher_menu_t;

typedef enum {
    RH_LAUNCHER_INPUT_UP,
    RH_LAUNCHER_INPUT_DOWN,
    RH_LAUNCHER_INPUT_SELECT,
    RH_LAUNCHER_INPUT_BACK
} rh_launcher_input_t;

typedef struct {
    rh_launcher_menu_t selected;
    rh_launcher_menu_t active;
} rh_launcher_state_t;

#define RH_LAUNCHER_VIEW_ITEM_COUNT RH_LAUNCHER_MENU_COUNT

typedef struct {
    const char *title;
    const char *footer;
    const char *message;
    const char *items[RH_LAUNCHER_VIEW_ITEM_COUNT];
    size_t item_count;
    rh_launcher_menu_t selected;
    int is_home;
} rh_launcher_view_t;

void rh_launcher_init(rh_launcher_state_t *state);
void rh_launcher_input(rh_launcher_state_t *state, rh_launcher_input_t input);
const char *rh_launcher_menu_label(rh_launcher_menu_t item);
void rh_launcher_get_view(const rh_launcher_state_t *state, rh_launcher_view_t *view);
