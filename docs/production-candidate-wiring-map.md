# RetroHandheld complete candidate wiring map

Status: GPIOs are assigned in the firmware target profile. The user reports the separate microSD module was tested successfully while powered from 5V through its onboard regulator. This confirms the user's SD-module test, not the complete console or every signal path. The current target profile sets `RH_HARDWARE_WIRING_CONFIRMED=1`, so the Retro-Go launcher/runtime path is compiled to initialize the configured display, SD, audio and input drivers. This flag is a build-time enable switch, not proof that the complete assembled console has been validated. Physical boot and each peripheral still require on-device verification.

Target: ESP32-S3 N16R8 (16 MB flash / 8 MB PSRAM). Preserve GPIO19/20 for native USB. Do not use GPIO35-37 (octal PSRAM). GPIO39/40 are JTAG-capable; using them for SD SPI means external JTAG is unavailable. GPIO38's module/carrier routing must be confirmed.

## Complete signal assignment

| Component | Signal | ESP32-S3 GPIO | Connect to |
|---|---|---:|---|
| ILI9488 + XPT2046 shared SPI2 | SCK | 12 | TFT SCK and touch T_CLK |
| ILI9488 + XPT2046 shared SPI2 | MOSI | 11 | TFT SDI and touch T_DIN |
| XPT2046 shared SPI2 | MISO | 13 | Touch T_DO only |
| ILI9488 | CS | 10 | TFT CS |
| ILI9488 | D/C | 9 | TFT DC/A0/RS |
| ILI9488 | RESET | 8 | TFT RESET |
| XPT2046 | T_CS | 7 | Touch T_CS |
| XPT2046 | T_IRQ | not connected | Polling; no IRQ pin assigned |
| TFT | SDO | not connected | Keep TFT SDO disconnected (prior display test worked this way) |
| microSD SPI3 | SCK | 38 | SD CLK/SCK |
| microSD SPI3 | MISO | 39 | SD DO/MISO |
| microSD SPI3 | MOSI | 40 | SD DI/MOSI |
| microSD SPI3 | CS | 41 | SD CS |
| Both PCF8574T modules | SDA | 6 | Both SDA pins |
| Both PCF8574T modules | SCL | 21 | Both SCL pins |
| Left joystick | VRx | 1 | ADC1 channel 0 |
| Left joystick | VRy | 2 | ADC1 channel 1 |
| Left joystick | SW | 14 | Active-low switch candidate |
| Right joystick | VRx | 4 | ADC1 channel 3 |
| Right joystick | VRy | 5 | ADC1 channel 4 |
| Right joystick | SW | 15 | Active-low switch candidate |
| MAX98357A | BCLK | 16 | BCLK |
| MAX98357A | LRC/WS | 17 | LRC/WS |
| MAX98357A | DIN | 18 | DIN |
| Native USB | D− / D+ | 19 / 20 | Reserved; do not connect peripherals |

## PCF8574T button wiring

Both expanders: VCC=3V3, GND=GND, SDA=GPIO6, SCL=GPIO21. Set address straps for 0x20 and 0x21. Verify the boards' pull-ups are to 3.3 V; never allow 5 V on ESP32 I/O. Each button connects its Pn input to common GND when pressed.

| Address | Port | Button |
|---|---|---|
| 0x20 | P0 | D-pad Up |
| 0x20 | P1 | D-pad Down |
| 0x20 | P2 | D-pad Left |
| 0x20 | P3 | D-pad Right |
| 0x20 | P4 | A |
| 0x20 | P5 | B |
| 0x20 | P6 | X |
| 0x20 | P7 | Y |
| 0x21 | P0 | L1 |
| 0x21 | P1 | L2 |
| 0x21 | P2 | R1 |
| 0x21 | P3 | R2 |
| 0x21 | P4 | Start |
| 0x21 | P5 | Select |
| 0x21 | P6 | Back |
| 0x21 | P7 | Quick Menu |

The four extra buttons are Start, Select, Back and Quick Menu. Back and Quick Menu are separate logical controls (not aliases for joystick clicks). The joystick push-switches map to USB L3/R3 only. Do not wire physical volume/brightness controls. Audio volume is intended to be controlled in software.

## Power and electrical cautions

- Establish a common ground between ESP32, display, SD, expanders and amplifier.
- Confirm the exact TFT module VCC and LED/backlight requirements before connecting either to 3V3 or 5V. Backlight GPIO/PWM is deliberately unassigned.
- The separate microSD module is confirmed by the user as a 5V-powered module with a built-in voltage regulator and has reportedly been tested. Its SPI pin assignment is GPIO38/39/40/41 as listed above. This does not by itself prove the full console's SD initialization path.
- MAX98357A speaker connects across SPK+ and SPK−, not from either speaker output to GND. Confirm amplifier supply and speaker impedance.
- Joystick analog outputs must remain within 0–3.3 V. The current software defaults invert both left-stick axes and the right-stick Y axis, matching the previously reported Minecraft orientation; right-stick X remains normal. Calibrate centers/dead zones and verify this orientation after bring-up. Stick-click switches are active-low on GPIO14/GPIO15, but are deliberately not injected into the Retro-Go console button mask: PCF8574T P6/P7 already implement Back/Quick Menu through Retro-Go's L3/R3 menu/option actions. The stick-click GPIOs are reserved for the separate USB HID gamepad mode.
- Battery was described as a 3.7 V Li-ion/LiPo cell, 4.2 V maximum. Do not treat it as LiFePO4; select the charger/protection/boost arrangement for the exact cell chemistry and rated current.

## Firmware activation gates

The target config records the GPIO assignments and enables the non-touch hardware runtime. XPT2046 touch remains runtime-disabled (`RG_GPIO_TOUCH_CS=-1`) because its MISO/CS wiring and calibration are not configured. USB HID remains intentionally disabled. A successful CI compile does not prove the display, SD, buttons, joysticks, amplifier, battery or speaker work on the assembled console; use a recoverable flash procedure and validate hardware after flashing. A successful CI compile does not prove the display, touch, SD, buttons, joysticks, USB HID, amplifier, battery or speaker work on the assembled console.
