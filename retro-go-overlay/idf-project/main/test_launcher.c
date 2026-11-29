#include <assert.h>
#include "launcher.h"

int main(void)
{
    rh_launcher_state_t s;
    rh_launcher_init(&s);
    assert(s.selected == RH_LAUNCHER_HOME && s.active == RH_LAUNCHER_HOME);
    assert(rh_launcher_menu_label(RH_LAUNCHER_HOME)[0] == 'P');
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_UP);
    assert(s.selected == RH_LAUNCHER_ABOUT);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_DOWN);
    assert(s.selected == RH_LAUNCHER_HOME);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_DOWN);
    assert(s.selected == RH_LAUNCHER_GAMES);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_SELECT);
    assert(s.active == RH_LAUNCHER_GAMES);
    rh_launcher_input(&s, RH_LAUNCHER_INPUT_BACK);
    assert(s.active == RH_LAUNCHER_HOME && s.selected == RH_LAUNCHER_HOME);
    rh_launcher_input(NULL, RH_LAUNCHER_INPUT_DOWN);
    assert(rh_launcher_menu_label((rh_launcher_menu_t)99)[0] == 'U');
    return 0;
}
