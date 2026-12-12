#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "input_mapper.h"
#include "usb_gamepad_report.h"

int main(void)
{
    uint8_t report[RH_USB_GAMEPAD_REPORT_SIZE];
    memset(report, 0xA5, sizeof(report));

    rh_usb_gamepad_build_report(report, 0, 0, 0, 0, 0);
    assert(report[0] == 0 && report[1] == 0 && report[2] == 8);
    for (unsigned i = 3; i < RH_USB_GAMEPAD_REPORT_SIZE; ++i)
        assert(report[i] == 0);

    const uint32_t all_buttons = RH_BUTTON_A | RH_BUTTON_B | RH_BUTTON_X |
        RH_BUTTON_Y | RH_BUTTON_L1 | RH_BUTTON_R1 | RH_BUTTON_L2 |
        RH_BUTTON_R2 | RH_BUTTON_L3 | RH_BUTTON_R3 |
        RH_BUTTON_START | RH_BUTTON_SELECT | RH_BUTTON_BACK |
        RH_BUTTON_QUICK_MENU;
    rh_usb_gamepad_build_report(report, all_buttons, 0, 0, 0, 0);
    assert(report[0] == 0xFF && report[1] == 0x3F);
    assert(report[2] == 8);

    rh_usb_gamepad_build_report(report, RH_BUTTON_UP, -32768, 32767, -1, 1);
    assert(report[2] == 0);
    assert(report[3] == 0x00 && report[4] == 0x80);
    assert(report[5] == 0xFF && report[6] == 0x7F);
    assert(report[7] == 0xFF && report[8] == 0xFF);
    assert(report[9] == 0x01 && report[10] == 0x00);

    rh_usb_gamepad_build_report(report, RH_BUTTON_UP | RH_BUTTON_RIGHT, 0, 0, 0, 0);
    assert(report[2] == 1);
    rh_usb_gamepad_build_report(report, RH_BUTTON_RIGHT | RH_BUTTON_DOWN, 0, 0, 0, 0);
    assert(report[2] == 3);
    rh_usb_gamepad_build_report(report, RH_BUTTON_DOWN | RH_BUTTON_LEFT, 0, 0, 0, 0);
    assert(report[2] == 5);
    rh_usb_gamepad_build_report(report, RH_BUTTON_LEFT | RH_BUTTON_UP, 0, 0, 0, 0);
    assert(report[2] == 7);
    rh_usb_gamepad_build_report(report, RH_BUTTON_UP | RH_BUTTON_DOWN, 0, 0, 0, 0);
    assert(report[2] == 8);

    assert(rh_usb_gamepad_report_descriptor_size > 50);
    puts("USB HID gamepad report tests passed");
    return 0;
}
