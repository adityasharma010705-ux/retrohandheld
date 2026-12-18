#include "retrohandheld_input_map.h"

#include "input_mapper.h"

uint32_t rh_retrohandheld_map_buttons(uint32_t buttons)
{
    uint32_t keys = 0;
    if (buttons & RH_BUTTON_UP) keys |= (1u << 0);
    if (buttons & RH_BUTTON_RIGHT) keys |= (1u << 1);
    if (buttons & RH_BUTTON_DOWN) keys |= (1u << 2);
    if (buttons & RH_BUTTON_LEFT) keys |= (1u << 3);
    if (buttons & RH_BUTTON_SELECT) keys |= (1u << 4);
    if (buttons & RH_BUTTON_START) keys |= (1u << 5);
    if (buttons & RH_BUTTON_BACK) keys |= (1u << 6); /* Back -> Retro-Go MENU */
    if (buttons & RH_BUTTON_QUICK_MENU) keys |= (1u << 7); /* Quick Menu -> Retro-Go OPTION */
    if (buttons & RH_BUTTON_A) keys |= (1u << 8);
    if (buttons & RH_BUTTON_B) keys |= (1u << 9);
    if (buttons & RH_BUTTON_X) keys |= (1u << 10);
    if (buttons & RH_BUTTON_Y) keys |= (1u << 11);
    if (buttons & RH_BUTTON_L1) keys |= (1u << 12); /* L1 -> L, normal */
    if (buttons & RH_BUTTON_R1) keys |= (1u << 13); /* R1 -> R, normal */
    return keys;
}

uint32_t rh_retrohandheld_map_buttons_with_turbo(uint32_t buttons, int turbo_on)
{
    uint32_t keys = rh_retrohandheld_map_buttons(buttons);
    /* L2/R2 are independent rapid-fire versions of L/R. They only pulse
       while held; normal L1/R1 remain continuously active. */
    if (turbo_on && (buttons & RH_BUTTON_L2)) keys |= (1u << 12);
    if (turbo_on && (buttons & RH_BUTTON_R2)) keys |= (1u << 13);
    return keys;
}

uint32_t rh_retrohandheld_option_press_edge(uint32_t keys, uint32_t *previous_keys)
{
    const uint32_t option = (1u << 7);
    if (!previous_keys)
        return keys & ~option;
    const int option_was_down = (*previous_keys & option) != 0;
    const int option_is_down = (keys & option) != 0;
    *previous_keys = keys;
    if (option_is_down && option_was_down)
        keys &= ~option;
    return keys;
}
