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
    if (buttons & (RH_BUTTON_L1 | RH_BUTTON_L2)) keys |= (1u << 12); /* L */
    if (buttons & (RH_BUTTON_R1 | RH_BUTTON_R2)) keys |= (1u << 13); /* R */
    /* Volume buttons are consumed directly by the audio adapter. They are
     * intentionally not emitted as RG_KEY bits (RG_KEY_COUNT is 14). */
    return keys;
}
