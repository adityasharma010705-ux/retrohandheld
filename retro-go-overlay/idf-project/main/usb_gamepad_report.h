#pragma once

#include <stddef.h>
#include <stdint.h>

#define RH_USB_GAMEPAD_REPORT_SIZE 11u
#define RH_USB_GAMEPAD_REPORT_DESCRIPTOR_SIZE 78u

/* One standard HID gamepad input report:
 * 14 buttons, 4-bit hat switch, four signed 16-bit axes.
 * Axes are already calibrated and normalized to [-32768, 32767]. */
typedef struct {
    uint16_t buttons;
    uint8_t hat;
    int16_t x;
    int16_t y;
    int16_t rx;
    int16_t ry;
} rh_usb_gamepad_state_t;

extern const uint8_t rh_usb_gamepad_report_descriptor[RH_USB_GAMEPAD_REPORT_DESCRIPTOR_SIZE];
extern const size_t rh_usb_gamepad_report_descriptor_size;

/* Convert the console's logical controls to a host-facing HID report. */
void rh_usb_gamepad_build_report(uint8_t report[RH_USB_GAMEPAD_REPORT_SIZE],
                                 uint32_t pressed,
                                 int16_t left_x, int16_t left_y,
                                 int16_t right_x, int16_t right_y);
