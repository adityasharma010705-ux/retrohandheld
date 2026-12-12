#pragma once

#include <stdint.h>
#include "usb_gamepad_report.h"

/* Sample the shared console input adapter and encode one HID input report.
 * Returns 0 on success or a negative value when hardware input is unavailable. */
int rh_usb_gamepad_read_report(uint8_t report[RH_USB_GAMEPAD_REPORT_SIZE]);
