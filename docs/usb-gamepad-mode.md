# Wired USB HID gamepad mode

**Status: HID report format, controller input bridge and Espressif TinyUSB HID transport added; CI build and physical host enumeration remain pending. A console/USB mode-selection state machine is not implemented yet.**

## Goal

Allow the RetroHandheld ESP32-S3 to act as a standard wired USB HID gamepad for a host PC or USB-OTG Android device. Bluetooth is out of scope.

## Hardware constraints

- Use the **built-in USB connector on the ESP32-S3 N16R8 development board** with a USB data cable; do not add a separate USB socket or jumper wires for D+/D-.
- The connector used for HID must be the board's native ESP32-S3 USB data port, routed to GPIO19 (D-) and GPIO20 (D+). Some carrier boards have both a native USB port and a USB-to-UART port; the latter is not the HID port. Confirm the connector against the exact carrier-board markings/schematic before relying on it.
- Keep GPIO19 and GPIO20 reserved for USB; never allocate them to buttons, display, storage, or audio.
- ESP32-S3 USB Serial/JTAG and USB-OTG/TinyUSB share the internal PHY. The firmware build must select a compatible USB configuration; do not assume the existing USB serial console can remain active unchanged while TinyUSB HID owns the port.
- Host must support USB HID game controllers; Android additionally needs USB-OTG host capability.
- Do not assume the console can be USB-host and USB-device simultaneously on one connector.

## User flow

1. Dashboard offers **USB Gamepad Mode**.
2. User selects it; firmware exits any running emulator cleanly and switches to the USB HID application.
3. Device enumerates as a USB HID gamepad.
4. A local controller-test screen shows button and axis states.
5. User exits the mode from the handheld UI, or safely disconnects and reboots to return to console mode.

## HID report mapping

| Handheld input | HID control |
|---|---|
| D-pad UP/DOWN/LEFT/RIGHT | Hat switch |
| A, B, X, Y | Four face buttons |
| L1, R1 | Buttons 5 and 6 |
| L2, R2 | Digital buttons 7 and 8 (the hardware has no analog trigger sensors) |
| START, SELECT | Start and Back buttons |
| L3, R3 | Stick-click buttons |
| Left joystick X/Y | X/Y axes |
| Right joystick X/Y | Rx/Ry axes |

The HID report descriptor and button numbering are defined in `usb_gamepad_report.c`: 12 digital buttons, a 4-bit hat switch (0–7 directions; 8 neutral/null), and four signed 16-bit axes (X/Y/Rx/Ry). The 11-byte input report is built by a host-testable pure-C encoder. L2/R2 are digital buttons because the handheld has no separate analog trigger sensors. Joystick push-switches on GPIO14/15 map to L3/R3. The controller snapshot is shared with a TinyUSB HID report bridge; touchscreen virtual controls are excluded from the external gamepad report. Espressif `esp_tinyusb` is declared as an IDF component dependency and the HID class is enabled in `sdkconfig.defaults`. The report task sends the 11-byte report every 8 ms while the host is mounted. The USB mode-selection state machine and physical host enumeration are still outstanding.

## Firmware architecture

- Keep the console launcher/emulator runtime separate from the USB gamepad application.
- Reuse the existing input abstraction so joystick inversion, ADC calibration, button debounce and dead-zone handling are consistent.
- Add a USB-mode state machine: CONSOLE -> EXIT_EMULATOR -> USB_HID_INIT -> USB_HID_ACTIVE -> USB_HID_STOP -> CONSOLE_RESTART.
- TinyUSB/HID currently starts only when `RH_HARDWARE_WIRING_CONFIRMED` is explicitly enabled; keep it disabled until the physical wiring and native USB connector are confirmed.
- If the selected Retro-Go/ESP-IDF build does not expose a safe native USB device path, add a separately built ESP-IDF component/application rather than mixing Arduino-only USBHIDGamepad APIs into the current IDF target.
- Provide an explicit exit/restart path; unplugging the cable must not leave the console in a half-initialised USB state.
- Avoid advertising composite USB storage or serial functions until descriptor coexistence is deliberately implemented and tested.

## Validation before release

- [ ] Confirm exact ESP32-S3 board connector is native USB OTG, not USB-UART.
- [ ] Confirm the project ESP-IDF version and TinyUSB configuration/dependency.
- [x] Compile and host-test the HID report encoder and mapping in CI.\n- [x] Integrate the report encoder with Espressif TinyUSB HID transport.
- [ ] Add the USB-mode selection/state machine and safe return to console mode.
- [ ] Verify enumeration and report descriptor on Windows and Linux.
- [ ] Verify Android USB-OTG recognition on a compatible phone/tablet.
- [ ] Verify every button, both sticks, trigger ranges, hat directions and neutral state.
- [ ] Verify disconnect/reconnect, repeated mode entry/exit and no interference with normal console boot.
- [ ] Confirm native USB D+/D- remain dedicated and no GPIO pin-map collision exists.

A successful compile is not proof of physical USB enumeration. Do not call this feature ready or flash-ready until host-device testing is completed.
