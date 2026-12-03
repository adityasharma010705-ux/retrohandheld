# Preliminary ESP32-S3 N16R8 console pin map

Status: staged bring-up. Only candidate ILI9488 display pins are enabled in the display-test firmware; touch, SD, buttons, joysticks and audio remain disabled. No physical hardware has been connected or tested.

## Board identification and visible header

The supplied board photograph shows an ESP32-S3 N16R8 development board. Visible header labels in the supplied clear board photo include GPIO 1, 2, 4–18 (including GPIO14), 20, 21, 35–42, 43/RX, 44/TX, 45–48, GPIO0, GPIO3, GPIO46, 3V3, 5V, GND and RST/EN. GPIO19 is not visibly broken out. The photo confirms the candidate pins are present on this carrier header; it does not verify module wiring.

The module is N16R8 (octal PSRAM). Do not use GPIO35, GPIO36 or GPIO37: these are occupied by octal PSRAM. Avoid GPIO0, GPIO3, GPIO45 and GPIO46 for attached peripherals because they are strapping pins. GPIO19/20 are native USB D-/D+; preserve them for USB. GPIO43/44 are UART0 TX/RX; preserve for programming/debug where possible. GPIO39/40 are JTAG MTCK/MTDO signals on the ESP32-S3; GPIO38 has an FSPIWP alternate function. GPIO39/40 may be repurposed as GPIO only if external JTAG debugging is not needed.

## Proposed allocation

The assignments below are a complete provisional map. Only the ILI9488 display subset is currently enabled for the first display test. Do not treat this table as an approved full-system wiring diagram. The board photo confirms the candidate GPIO labels, and the user accepts losing external JTAG if needed; module pin labels, voltage requirements, and physical connections must still be checked before enabling firmware.

| Function | ESP32 GPIO | Notes |
|---|---:|---|
| Display/touch SPI2 SCK | 12 | Candidate only: TFT SCK + XPT2046 T_CLK; display uses SPI2_HOST |
| Display/touch SPI2 MOSI | 11 | Candidate only: TFT SDI + XPT2046 T_DIN |
| Display/touch SPI2 MISO | 13 | Candidate only: XPT2046 T_DO; verify whether TFT SDO is routed |
| Separate microSD SPI3 SCK | 38 | Provisional; verify carrier routing / FSPIWP alternate function |
| Separate microSD SPI3 MOSI | 40 | Provisional; uses a JTAG-capable pin |
| Separate microSD SPI3 MISO | 39 | Provisional; uses a JTAG-capable pin |

| TFT CS | 10 | Display chip select; matches `docs/first-display-wiring.md` |
| TFT RESET | 8 | Display reset; matches `docs/first-display-wiring.md` |
| TFT DC / A0 | 9 | Display data/command; matches `docs/first-display-wiring.md` |
| XPT2046 T_CS | 7 | Touch chip select, separate from TFT CS |
| XPT2046 T_IRQ | Unconnected | Optional; polling is used, freeing GPIO6 for I²C |
| Left joystick X | GPIO1 / ADC1_CHANNEL_0 | ADC1 channel enum is 0 (not GPIO number 1) |
| Left joystick Y | GPIO2 / ADC1_CHANNEL_1 | ADC1 channel enum is 1 (not GPIO number 2) |
| Right joystick X | GPIO4 / ADC1_CHANNEL_3 | ADC1 channel enum is 3 (not GPIO number 4) |
| Right joystick Y | GPIO5 / ADC1_CHANNEL_4 | ADC1 channel enum is 4 (not GPIO number 5) |
| MAX98357 BCLK | 15 | I2S bit clock |
| MAX98357 LRC/WS | 16 | I2S word select |
| MAX98357 DIN | 17 | I2S data out from ESP32 |
| External microSD CS | 21 | Provisional separate-SPI3 chip select |
| PCF8574T SDA | 14 | Provisional I²C bus pin |
| PCF8574T SCL | 18 | Provisional I²C bus pin |
| VOLUME_DOWN | 6 | Provisional active-low direct input; XPT2046 IRQ remains unconnected |
| VOLUME_UP | 47 | Provisional active-low direct input |


## Button GPIO expansion decision

The requested button harness uses one common ground rail and one independent signal wire per button. A row/column matrix is not electrically equivalent: matrix switches connect row and column nets rather than each switch sharing the same common GND. The selected design uses two PCF8574T expanders, not the legacy direct-GPIO matrix scanner.

The 18 independent button signals plus the display, touch, separate SD bus, I2S audio and four joystick ADC axes exceed the practical GPIO budget of this board. See [GPIO budget and button expansion](gpio-budget-and-button-expansion.md). The selected architecture is two PCF8574T 8-bit I2C expanders for sixteen buttons, with VOL− and VOL+ on two direct ESP32 GPIO inputs. Expander #1 P0–P7: UP, DOWN, LEFT, RIGHT, A, B, X, Y. Expander #2 P0–P7: L1, L2, R1, R2, L3, R3, START, SELECT. Set distinct 7-bit I2C addresses, for example 0x20 and 0x21, using A0–A2. Both modules share 3.3 V, GND, SDA and SCL; all switches retain individual signal wires and one common ground rail. The proposed allocation uses GPIO14 for SDA and GPIO18 for SCL. The user has accepted sacrificing external JTAG if needed; the proposed SD bus uses GPIO39/40, which are JTAG-capable. GPIO38 is also assigned to SD SCK, subject to confirming the module and carrier routing. These remain candidate assignments, not approved wiring.

The existing 4×4 matrix scanner remains in the repository for software tests or a future alternative harness only. It is not the selected wiring plan and is not enabled by the firmware.

## Built-in display microSD socket (not used)

The user has confirmed that storage will use the separate external microSD SPI module, not the microSD socket fitted to the back of the TFT PCB. Leave the four exposed SD pads beside the display's socket unconnected; do not route them to the ESP32 or mount the display-board socket in firmware. The external microSD module remains the sole planned storage device on SPI3, using the provisional GPIO38/40/39/21 assignments listed above.

## Separate microSD SPI module

The selected module reference image shows a 74LVC125A buffer/level-shifter IC and a voltage-regulator IC, with pins labelled CS, SCK, MOSI, MISO, VCC and GND. The supplied product image appears to match this design; the actual physical board and its markings still need to be checked before wiring.

- The current Retro-Go target assigns the display to SPI2_HOST and storage to SPI3_HOST. The XPT2046 may share the display's SPI2 bus if the actual TFT breakout routes it that way.
- The provisional SPI3 allocation is SCK=GPIO38, MOSI=GPIO40, MISO=GPIO39 and CS=GPIO21. The actual SD module and carrier header still need physical verification before wiring.
- Do not wire the microSD module to the proposed display/touch SPI2 clock/data pins based on this candidate map. The older shared-SPI wording was inconsistent with the current target configuration.
- The regulator and 74LVC125A circuitry do not mean arbitrary supply voltage is safe. Confirm the module's specified VCC range and exact board revision. ESP32 GPIO must remain at 3.3 V logic and must never receive 5 V.
- Connect common GND. Do not connect the TFT's onboard SD socket in parallel unless its CS and SPI routing are positively identified; the separate SD module is the planned storage device.

## Electrical and validation warnings

1. ESP32 GPIO is 3.3 V logic and is not 5 V tolerant. Do not feed 5 V into any GPIO or ADC input.
2. Power each PS2 joystick module from 3.3 V; confirm its analog outputs stay within 0–3.3 V before connecting to ADC pins.
3. Do not assume the TFT VCC pin accepts 5 V. Confirm the exact module's regulator/logic-level circuitry before powering it.
4. Do not connect TFT LED/backlight directly to a GPIO until its current and polarity are known. Use the module's specified supply/driver.
5. Power the MAX98357 from the supply recommended for its breakout. Connect speaker only to the amplifier's differential speaker outputs, never to ESP32 GPIO or GND.
6. The button matrix requires suitable per-switch diodes to avoid ghosting.
7. The supplied board photo confirms the visible header labels used by this candidate map, including GPIO14 and GPIO38–GPIO40. It does not verify peripheral wiring, electrical compatibility, or ADC channel selection. Re-check module pin labels before applying power.
8. This is a planning document, not a validated electrical schematic. Only the candidate ILI9488 display pins are active in the display-test build; no physical hardware is tested. The merged display-stage package is generated by CI, but flash only after confirming the actual module pin labels and voltage compatibility. The full console firmware is not flash-ready.

## Next hardware evidence needed

A clear photo of the actual separate microSD module is still needed to verify its ICs and pin labels. Confirm the MAX98357 breakout supply before powering it. The external-JTAG trade-off for the proposed GPIO39/40 SD signals has been accepted. The exact peripheral wiring and electrical requirements still need verification.

## Matrix-to-firmware mapping

| Matrix row | Column 0 | Column 1 | Column 2 | Column 3 |
|---|---|---|---|---|
| R0 | D-pad Up | D-pad Down | D-pad Left | D-pad Right |
| R1 | A | B | X | Y |
| R2 | L1 | L2 | R1 | R2 |
| R3 | L3 | R3 | Start | Select |

The portable mapping and controller-runtime integration are host-tested in CI. This does not configure physical GPIOs or prove the switch/diode wiring; the ESP-IDF row/column adapter and exact pin assignments remain future hardware bring-up work.

## ADC channel numbering note

The four joystick macros in the Retro-Go target configuration must be ESP-IDF `adc_channel_t` values, not raw GPIO numbers. For the proposed GPIOs, use `ADC1_CHANNEL_0` for GPIO1, `ADC1_CHANNEL_1` for GPIO2, `ADC1_CHANNEL_3` for GPIO4, and `ADC1_CHANNEL_4` for GPIO5. Keep the hardware macros disabled until the physical joystick module outputs and supply voltage are checked.
