# Preliminary ESP32-S3 N16R8 console pin map

Status: proposed wiring plan only. GPIOs are not enabled in firmware and no hardware has been connected or tested.

## Board identification and visible header

The supplied board photograph shows an ESP32-S3 N16R8 development board. Visible header labels include GPIO 1, 2, 4–13, 15–18, 20, 21, 35–42, 43/RX, 44/TX, 45–48, GPIO0, GPIO3, GPIO46, 3V3, 5V, GND and EN. GPIO14 and GPIO19 are not visibly broken out on this carrier.

The module is N16R8 (octal PSRAM). Do not use GPIO35, GPIO36 or GPIO37: these are occupied by octal PSRAM. Avoid GPIO0, GPIO3, GPIO45 and GPIO46 for attached peripherals because they are strapping pins. GPIO19/20 are native USB D-/D+; preserve them for USB. GPIO43/44 are UART0 TX/RX; preserve for programming/debug where possible. GPIO38–42 are JTAG-capable but usable as GPIO if JTAG is not required.

## Proposed allocation

| Function | ESP32 GPIO | Notes |
|---|---:|---|
| Shared SPI SCK | 12 | TFT SCK + XPT2046 T_CLK + optional microSD SCK |
| Shared SPI MOSI | 11 | TFT SDI + XPT2046 T_DIN + optional microSD MOSI |
| Shared SPI MISO | 13 | TFT SDO + XPT2046 T_DO + optional microSD MISO; verify TFT SDO is actually routed |
| TFT DC / A0 | 10 | Display data/command |
| TFT RESET | 9 | Display reset |
| TFT CS | 8 | Display chip select |
| XPT2046 T_CS | 7 | Touch chip select, separate from TFT CS |
| XPT2046 T_IRQ | 6 | Optional touch interrupt |
| Left joystick X | 1 | ADC1 input |
| Left joystick Y | 2 | ADC1 input |
| Right joystick X | 4 | ADC1 input |
| Right joystick Y | 5 | ADC1 input |
| MAX98357 BCLK | 15 | I2S bit clock |
| MAX98357 LRC/WS | 16 | I2S word select |
| MAX98357 DIN | 17 | I2S data out from ESP32 |
| External microSD CS | 21 | Only if a separate microSD module is used; SPI clock/data shared above |

## Direct 4x4 button matrix (no expander)

No MCP23017 or PCF8574 is required. Use a 4-row × 4-column switch matrix to read the 16 controls using 8 GPIOs. Add one small signal diode per switch (for example 1N4148) to prevent ghosting when multiple buttons are held. The matrix scanner is implemented in `button_matrix.c`. `rh_button_matrix_to_buttons()` maps each matrix position to the shared logical button mask, and `rh_controller_runtime_scan_matrix()` feeds those buttons through the same debounce/edge/repeat pipeline used by the joystick input. Board-specific row/column GPIO configuration remains disabled until the final wiring is confirmed.

| Matrix position | Button |
|---|---|
| R0C0–R0C3 | D-pad Up, Down, Left, Right |
| R1C0–R1C3 | A, B, X, Y |
| R2C0–R2C3 | L1, L2, R1, R2 |
| R3C0–R3C3 | Left stick (L3), Right stick (R3), Start, Select |

The matrix uses 8 GPIOs instead of 16 direct button inputs. Each scan drives one row at a time and reads the four columns. The electrical diode orientation and row/column polarity must be kept consistent with the eventual ESP-IDF adapter. Do not connect the switches until the exact GPIO header and matrix wiring are reviewed.

## Separate microSD SPI module

The selected module reference image shows a 74LVC125A buffer/level-shifter IC and a voltage-regulator IC, with pins labelled CS, SCK, MOSI, MISO, VCC and GND. The supplied product image appears to match this design; the actual physical board and its markings still need to be checked before wiring.

- Candidate SPI sharing: GPIO12 SCK, GPIO11 MOSI and GPIO13 MISO are shared with the TFT and XPT2046. Each peripheral must have its own chip-select line.
- Candidate separate SD chip select: GPIO21, subject to final header/wiring verification.
- The regulator and 74LVC125A circuitry do not mean arbitrary supply voltage is safe. Confirm the module's specified VCC range and exact board revision. ESP32 GPIO must remain at 3.3 V logic and must never receive 5 V.
- Connect common GND. Do not connect the TFT's onboard SD socket in parallel unless its CS and SPI routing are positively identified; the separate SD module is the planned storage device.

## Electrical and validation warnings

1. ESP32 GPIO is 3.3 V logic and is not 5 V tolerant. Do not feed 5 V into any GPIO or ADC input.
2. Power each PS2 joystick module from 3.3 V; confirm its analog outputs stay within 0–3.3 V before connecting to ADC pins.
3. Do not assume the TFT VCC pin accepts 5 V. Confirm the exact module's regulator/logic-level circuitry before powering it.
4. Do not connect TFT LED/backlight directly to a GPIO until its current and polarity are known. Use the module's specified supply/driver.
5. Power the MAX98357 from the supply recommended for its breakout. Connect speaker only to the amplifier's differential speaker outputs, never to ESP32 GPIO or GND.
6. The button matrix requires suitable per-switch diodes to avoid ghosting.
7. Confirm the board's exact header pin labels against the physical board before wiring. The photograph is slightly blurred, and GPIO14 is not visible on the carrier header.
8. This is a planning document, not a validated electrical schematic. No GPIO assignments are active in firmware, no hardware is tested, and no flash-ready hardware build is claimed.

## Next hardware evidence needed

A clear photo of the actual separate microSD module is still needed to verify that its ICs and pin labels match the reference image. Confirm the MAX98357 breakout supply before powering it.

## Matrix-to-firmware mapping

| Matrix row | Column 0 | Column 1 | Column 2 | Column 3 |
|---|---|---|---|---|
| R0 | D-pad Up | D-pad Down | D-pad Left | D-pad Right |
| R1 | A | B | X | Y |
| R2 | L1 | L2 | R1 | R2 |
| R3 | L3 | R3 | Start | Select |

The portable mapping and controller-runtime integration are host-tested in CI. This does not configure physical GPIOs or prove the switch/diode wiring; the ESP-IDF row/column adapter and exact pin assignments remain future hardware bring-up work.
