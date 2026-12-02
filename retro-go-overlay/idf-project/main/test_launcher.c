#include <assert.h>
#include <string.h>
#include "launcher.h"

int main(void)
{
    rh_launcher_state_t s;
    rh_launcher_view_t view;
    rh_launcher_init(&s);
    assert(s.selected == RH_LAUNCHER_HOME && s.active == RH_LAUNCHER_HOME);
    assert(rh_launcher_menu_label(RH_LAUNCHER_HOME)[0] == 'P');

    rh_launcher_get_view(&s, &view);
    assert(view.is_home && view.item_count == RH_LAUNCHER_MENU_COUNT);
    assert(strcmp(view.title, "RetroHandheld") == 0);
    assert(strcmp(view.items[0], "Play") == 0);
    assert(strcmp(view.footer, "A: Open  B: Back") == 0);

    rh_launcher_input(&s, RH_LAUNCHER_INPUT_UP);
    assert(s.selected == RH_LAUNCHER_ABOUT);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_DOWN);
    assert(s.selected == RH_LAUNCHER_HOME);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_DOWN);
    assert(s.selected == RH_LAUNCHER_GAMES);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_SELECT);
    assert(s.active == RH_LAUNCHER_GAMES);

    rh_launcher_get_view(&s, &view);
    assert(!view.is_home && view.is_games && view.item_count == 0);
    assert(strcmp(view.title, "Games Library") == 0);
    assert(strstr(view.message, "/sd/roms") != NULL);
    assert(strcmp(view.footer, "B: Back") == 0);

    rh_rom_entry_t roms[2] = {0};
    strcpy(roms[0].filename, "mario.nes");
    roms[0].system = RH_ROM_SYSTEM_NES;
    strcpy(roms[1].filename, "zelda.gb");
    roms[1].system = RH_ROM_SYSTEM_GB;
    rh_launcher_set_roms(&s, roms, 2);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_DOWN);
    rh_launcher_get_view(&s, &view);
    assert(view.is_games && view.item_count == 2 && view.selected_index == 1);
    assert(strcmp(view.items[1], "zelda.gb") == 0);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_UP);
    rh_launcher_get_view(&s, &view);
    assert(view.selected_index == 0 && strcmp(view.items[0], "mario.nes") == 0);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_DOWN);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_SELECT);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_UP);
    const rh_rom_entry_t *launch = rh_launcher_consume_launch_request(&s);
    assert(launch && strcmp(launch->filename, "zelda.gb") == 0);
    assert(rh_launcher_consume_launch_request(&s) == NULL);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_BACK);
    assert(s.active == RH_LAUNCHER_HOME && s.selected == RH_LAUNCHER_HOME);
    rh_launcher_input(NULL, RH_LAUNCHER_INPUT_DOWN);
    rh_launcher_get_view(NULL, &view);
    rh_launcher_get_view(&s, NULL);
    assert(rh_launcher_menu_label((rh_launcher_menu_t)99)[0] == 'U');
    rh_rom_entry_t many_roms[RH_LAUNCHER_MAX_ROMS + 1] = {0};
    rh_launcher_set_roms(&s, many_roms, RH_LAUNCHER_MAX_ROMS + 1);
    assert(s.rom_count == RH_LAUNCHER_MAX_ROMS);
    return 0;
}
