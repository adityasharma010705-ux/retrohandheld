#include "usb_gamepad_input.h"

#include "retrohandheld_input_adapter.h"

int rh_usb_gamepad_read_report(uint8_t report[RH_USB_GAMEPAD_REPORT_SIZE])
{
    if (!report)
        return -1;

    uint32_t pressed = 0;
    int16_t axes[4] = {0, 0, 0, 0};
    const int result = rh_retrohandheld_input_read_gamepad(&pressed, axes);
    if (result != 0)
        return result;

    rh_usb_gamepad_build_report(report, pressed,
                                axes[0], axes[1], axes[2], axes[3]);
    return 0;
}
