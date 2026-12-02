#pragma once

#include <stddef.h>
#include "rom_catalog.h"

#define RH_LAUNCHER_MAX_ROMS 256 /* 256 entries use about 34 KiB of static RAM */
#define RH_LAUNCHER_VIEW_ITEM_COUNT 10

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
    const rh_rom_entry_t *roms;
    size_t rom_count;
    size_t selected_rom;
    int launch_requested;
    size_t launch_index;
} rh_launcher_state_t;

typedef struct {
    const char *title;
    const char *footer;
    const char *message;
    const char *items[RH_LAUNCHER_VIEW_ITEM_COUNT];
    size_t item_count;
    rh_launcher_menu_t selected;
    size_t selected_index;
    int is_home;
    int is_games;
} rh_launcher_view_t;

void rh_launcher_init(rh_launcher_state_t *state);
void rh_launcher_input(rh_launcher_state_t *state, rh_launcher_input_t input);
size_t rh_launcher_scan_rom_directory(rh_launcher_state_t *state,
                                      const char *directory);
/* ROM entries are referenced, not copied; caller must keep them alive until replaced. */
void rh_launcher_set_roms(rh_launcher_state_t *state,
                          const rh_rom_entry_t *entries, size_t count);
int rh_launcher_select_rom(rh_launcher_state_t *state, size_t index);
const rh_rom_entry_t *rh_launcher_consume_launch_request(rh_launcher_state_t *state);
const char *rh_launcher_menu_label(rh_launcher_menu_t item);
void rh_launcher_get_view(const rh_launcher_state_t *state, rh_launcher_view_t *view);
