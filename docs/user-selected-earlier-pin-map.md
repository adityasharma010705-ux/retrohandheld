# RetroHandheld — user-selected earlier wiring profile

Status: selected by the user on 2026-12-10; not yet electrically validated or enabled in the firmware.

Target: ESP32-S3 N16R8, 16 MB flash / 8 MB PSRAM.

## Selected GPIO assignments

| Function | GPIO |
|---|---:|
| ILI9488 SCK / MOSI / MISO | 12 / 11 / 13 |
| ILI9488 CS / DC / RESET | 10 / 9 / 8 |
| XPT2046 touch CS | 7 |
| microSD SCK / MISO / MOSI / CS | 38 / 39 / 40 / 41 |
| PCF8574T SDA / SCL | 6 / 21 |
| Left joystick X / Y / switch | 1 / 2 / 14 |
| Right joystick X / Y / switch | 4 / 5 / 15 |
| MAX98357A BCLK / LRC(WS) / DIN | 16 / 17 / 18 |
| USB native D- / D+ | GPIO19 / GPIO20 reserved |

GPIO13 is the shared SPI MISO signal for the XPT2046 touch controller. The TFT SDO connection remains disconnected, as in the user's successful display test. Do not reconnect TFT SDO unless the exact board routing is confirmed.

## PCF8574T button assignments

Both expanders share 3.3 V, GND, SDA=GPIO6 and SCL=GPIO21. Use distinct addresses 0x20 and 0x21 (set address straps accordingly).

- Address 0x20: P0 Up, P1 Down, P2 Left, P3 Right, P4 A, P5 B, P6 X, P7 Y.
- Address 0x21: P0 L1, P1 L2, P2 R1, P3 R2, P4 Start, P5 Select, P6 Back, P7 Quick Menu.
- Buttons are active-low: each switch connects its expander input to GND when pressed. Confirm the module's pull-up voltage is 3.3 V; never expose ESP32 pins to 5 V.

## Important firmware and electrical status

This file records the user's chosen wiring; it does not prove that every wire or module pin has been physically inspected. The repository's current build still has hardware GPIOs disabled. Do not flash a compile-only artifact as the complete console firmware.

Before activating this profile in the target:
1. Confirm the actual TFT breakout labels and its supply/logic requirements. Keep TFT SDO disconnected; touch MISO is GPIO13.
2. Confirm the microSD socket/module routing really reaches the selected GPIO38/39/40/41 signals, and confirm its VCC requirements. GPIO39/40 are JTAG-capable pins, so external JTAG debugging is unavailable while they are used for SD.
3. Confirm both expander modules are PCF8574T, their addresses are 0x20 and 0x21, and SDA/SCL pull-ups are 3.3 V.
4. Verify joystick analog outputs stay within 0–3.3 V and calibrate center/deadzone and axis inversion.
5. Confirm MAX98357A supply and speaker wiring. Speaker connects only between the amplifier's differential speaker outputs, never to GND.
6. Verify the battery chemistry before selecting charging circuitry. A standard 3.7 V Li-ion/LiPo cell (4.2 V full) is not LiFePO4; TP4056 is for standard Li-ion/LiPo, not LiFePO4.

GPIO19/20 remain reserved for native USB. The four extra physical buttons are Start, Select, Back and Quick Menu; do not assign physical volume/brightness buttons.
