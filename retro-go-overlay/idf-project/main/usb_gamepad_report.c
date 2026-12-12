#include "usb_gamepad_report.h"

#include "input_mapper.h"

/* USB HID 1.11 Game Pad descriptor.
 * Button order: A, B, X, Y, L1, R1, L2, R2, L3, R3, Start, Select, Back, Quick Menu.
 * Hat values: 0=N, 1=NE, 2=E, 3=SE, 4=S, 5=SW, 6=W, 7=NW, 8=neutral.
 * Axes: X, Y, Rx, Ry as signed 16-bit values. */
const uint8_t rh_usb_gamepad_report_descriptor[] = {
    0x05, 0x01,       /* Usage Page (Generic Desktop) */
    0x09, 0x05,       /* Usage (Game Pad) */
    0xA1, 0x01,       /* Collection (Application) */
      0x05, 0x09,     /* Usage Page (Button) */
      0x19, 0x01,     /* Usage Minimum (Button 1) */
      0x29, 0x0E,     /* Usage Maximum (Button 14) */
      0x15, 0x00,     /* Logical Minimum (0) */
      0x25, 0x01,     /* Logical Maximum (1) */
      0x75, 0x01,     /* Report Size (1) */
      0x95, 0x0E,     /* Report Count (14) */
      0x81, 0x02,     /* Input (Data, Variable, Absolute) */
      0x75, 0x01,
      0x95, 0x02,
      0x81, 0x03,     /* Input (Constant padding) */
      0x05, 0x01,     /* Usage Page (Generic Desktop) */
      0x09, 0x39,     /* Usage (Hat Switch) */
      0x15, 0x00,     /* Logical Minimum (0) */
      0x25, 0x07,     /* Logical Maximum (7 = northwest) */
      0x35, 0x00,     /* Physical Minimum (0) */
      0x46, 0x3B, 0x01, /* Physical Maximum (315 degrees) */
      0x65, 0x14,     /* Unit (Degrees) */
      0x75, 0x04,
      0x95, 0x01,
      0x81, 0x42,     /* Input (Data, Variable, Absolute, Null State) */
      0x75, 0x04,
      0x95, 0x01,
      0x81, 0x03,     /* Input (Constant padding) */
      0x05, 0x01,
      0x09, 0x30,     /* Usage (X) */
      0x09, 0x31,     /* Usage (Y) */
      0x09, 0x33,     /* Usage (Rx) */
      0x09, 0x34,     /* Usage (Ry) */
      0x16, 0x00, 0x80, /* Logical Minimum (-32768) */
      0x26, 0xFF, 0x7F, /* Logical Maximum (32767) */
      0x75, 0x10,
      0x95, 0x04,
      0x81, 0x02,     /* Input (Data, Variable, Absolute) */
    0xC0              /* End Collection */
};
const size_t rh_usb_gamepad_report_descriptor_size =
    sizeof(rh_usb_gamepad_report_descriptor);

static uint8_t hat_from_dpad(uint32_t pressed)
{
    const int up = (pressed & RH_BUTTON_UP) != 0;
    const int down = (pressed & RH_BUTTON_DOWN) != 0;
    const int left = (pressed & RH_BUTTON_LEFT) != 0;
    const int right = (pressed & RH_BUTTON_RIGHT) != 0;

    if (up && down) return 8;
    if (left && right) return 8;
    if (up) return right ? 1 : (left ? 7 : 0);
    if (right) return down ? 3 : 2;
    if (down) return left ? 5 : 4;
    if (left) return 6;
    return 8;
}

static void put_i16_le(uint8_t *dst, int16_t value)
{
    const uint16_t bits = (uint16_t)value;
    dst[0] = (uint8_t)(bits & 0xFFu);
    dst[1] = (uint8_t)(bits >> 8);
}

void rh_usb_gamepad_build_report(uint8_t report[RH_USB_GAMEPAD_REPORT_SIZE],
                                 uint32_t pressed,
                                 int16_t left_x, int16_t left_y,
                                 int16_t right_x, int16_t right_y)
{
    if (!report) return;

    uint16_t buttons = 0;
    if (pressed & RH_BUTTON_A)      buttons |= 1u << 0;
    if (pressed & RH_BUTTON_B)      buttons |= 1u << 1;
    if (pressed & RH_BUTTON_X)      buttons |= 1u << 2;
    if (pressed & RH_BUTTON_Y)      buttons |= 1u << 3;
    if (pressed & RH_BUTTON_L1)    buttons |= 1u << 4;
    if (pressed & RH_BUTTON_R1)    buttons |= 1u << 5;
    if (pressed & RH_BUTTON_L2)    buttons |= 1u << 6;
    if (pressed & RH_BUTTON_R2)    buttons |= 1u << 7;
    if (pressed & RH_BUTTON_L3)    buttons |= 1u << 8;
    if (pressed & RH_BUTTON_R3)    buttons |= 1u << 9;
    if (pressed & RH_BUTTON_START) buttons |= 1u << 10;
    if (pressed & RH_BUTTON_SELECT)buttons |= 1u << 11;
    if (pressed & RH_BUTTON_BACK) buttons |= 1u << 12;
    if (pressed & RH_BUTTON_QUICK_MENU) buttons |= 1u << 13;

    report[0] = (uint8_t)(buttons & 0xFFu);
    report[1] = (uint8_t)(buttons >> 8);
    report[2] = hat_from_dpad(pressed);
    put_i16_le(&report[3], left_x);
    put_i16_le(&report[5], left_y);
    put_i16_le(&report[7], right_x);
    put_i16_le(&report[9], right_y);
}
