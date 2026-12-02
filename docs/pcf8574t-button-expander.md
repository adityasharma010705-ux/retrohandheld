# Dual PCF8574T button expander integration

## Selected wiring

Two PCF8574T 8-bit I2C expanders provide sixteen active-low button inputs. The two dedicated volume keys remain direct ESP32-S3 GPIO inputs.

| Device | 7-bit address | Port pins |
|---|---:|---|
| PCF8574T #1 | 0x20 | P0 UP, P1 DOWN, P2 LEFT, P3 RIGHT, P4 A, P5 B, P6 X, P7 Y |
| PCF8574T #2 | 0x21 | P0 L1, P1 L2, P2 R1, P3 R2, P4 L3, P5 R3, P6 START, P7 SELECT |

Both modules share SDA, SCL, 3.3 V and GND. Every button connects its assigned port pin to the common ground rail. No button matrix is used.

## Electrical requirements

- PCF8574T 7-bit address range is 0x20–0x27. The example addresses 0x20 and 0x21 require distinct A0–A2 strap settings; verify the silkscreen/jumpers on the actual module.
- Use 3.3 V supply and ensure SDA/SCL pull-ups are to 3.3 V. Confirm the breakout already has suitable pull-ups; if not, add external pull-ups (typically 4.7 kΩ) to 3.3 V. Some breakout boards pull I2C up to module VCC; do not power them at 5 V unless level shifting is confirmed.
- PCF8574 ports are quasi-bidirectional. Firmware writes 0xFF first to release all pins high for input use; pressed active-low switches read as zero.
- I2C clock defaults to 100 kHz.
- Current provisional carrier allocation: SDA=GPIO14, SCL=GPIO18, VOL−=GPIO6, VOL+=GPIO47. The firmware macros remain -1 and the hardware gate remains off until physical wiring and the GPIO/JTAG trade-off are confirmed.

## Firmware

`pcf8574_espidf.c` initializes the shared legacy ESP-IDF I2C master bus once, writes 0xFF to each device, and reads one byte from each address. The input adapter maps the two bytes to the sixteen abstract controller bits, then samples VOL− and VOL+ directly. Volume transitions retain the existing three-poll debounce. If one expander read fails, only that bank is treated as released; the other bank and the direct volume, touch and joystick inputs continue to be sampled.

The hardware runtime remains gated by `RH_HARDWARE_WIRING_CONFIRMED=0`. No physical GPIO pin assignment, I2C bus attachment, or hardware test is claimed. The host tests validate logical button mapping and the production ESP-IDF I²C adapter against stubbed ESP-IDF calls. The button-map regression also verifies that a failed bank is treated as released without suppressing valid presses from the other bank. They do not test bus waveforms, electrical pull-ups, actual PCF8574T modules, or the physical handheld.


## Mapping regression coverage

The production decoder is isolated in `pcf8574_button_map.c` so it can be tested without ESP-IDF or physical hardware. The CI host test now compiles that exact production function and checks:

- all released inputs (both bytes 0xFF) produce no pressed buttons;
- each of the sixteen pins independently produces exactly its assigned logical button;
- a simultaneous UP + L2 press produces both bits;
- all sixteen low inputs produce all sixteen button bits.

The test was also compiled locally with GCC using `-std=c11 -Wall -Wextra -Werror` and passed. This validates the byte-to-button mapping only; it does not test I2C electrical behavior, expander modules, or the ESP-IDF target build.


## ESP-IDF adapter host regression test

`test_pcf8574_espidf.c` compiles the production `pcf8574_espidf.c` against small test-only ESP-IDF header stubs. Mock I²C calls verify that the shared bus is configured/installed once, both device addresses are initialized with 0xFF, each device reads its own byte, a second device cannot silently change the bus pins, failed writes leave the device unavailable, failed reads preserve the caller's output byte, and deinitializing a device does not uninstall the shared bus. The test is included in `.github/workflows/build.yml`.


## Input adapter failure handling

The input adapter starts with both expander banks released for each poll. It reads each device independently and passes both success flags to the production `rh_pcf8574_samples_to_buttons()`. A failed read therefore cannot leave stale pressed bits latched, nor does one expander failure abort sampling of the remaining controls. Initialization failure paths also reset the two configured volume GPIOs; the static pin state starts at an invalid sentinel so deinitialization before initialization cannot accidentally reset GPIO0.
