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
    if (buttons & (RH_BUTTON_L2 | RH_BUTTON_L3)) keys |= (1u << 6); /* MENU */
    if (buttons & (RH_BUTTON_R2 | RH_BUTTON_R3)) keys |= (1u << 7); /* OPTION */
    if (buttons & RH_BUTTON_A) keys |= (1u << 8);
    if (buttons & RH_BUTTON_B) keys |= (1u << 9);
    if (buttons & RH_BUTTON_X) keys |= (1u << 10);
    if (buttons & RH_BUTTON_Y) keys |= (1u << 11);
    if (buttons & RH_BUTTON_L1) keys |= (1u << 12);
    if (buttons & RH_BUTTON_R1) keys |= (1u << 13);
    if (buttons & RH_BUTTON_VOLUME_DOWN) keys |= RH_RETROHANDHELD_KEY_VOLUME_DOWN;
    if (buttons & RH_BUTTON_VOLUME_UP) keys |= RH_RETROHANDHELD_KEY_VOLUME_UP;
    return keys;
}
