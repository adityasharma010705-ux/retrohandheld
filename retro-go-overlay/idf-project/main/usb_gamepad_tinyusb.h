#pragma once

#include "esp_err.h"

/* Install the native USB HID gamepad device and start its report task. */
esp_err_t rh_usb_gamepad_tinyusb_start(void);
