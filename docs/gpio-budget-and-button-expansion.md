# ESP32-S3 GPIO budget and button wiring decision

## Why the current direct-GPIO plan cannot be wired as written

The YD-ESP32-S3 N16R8 header exposes a finite set of GPIOs. The board pinout identifies GPIO35–37 with octal flash/PSRAM, GPIO19/20 with native USB, GPIO43/44 with UART0, and GPIO0/3/45/46 as pins that need special care. GPIO48 is also used by the onboard RGB LED. GPIO38–42 can be GPIOs but are JTAG-capable and should be treated as conditional if JTAG debugging is needed.

The console currently calls for these independent signals:

| Subsystem | GPIO signals |
|---|---:|
| ILI9488 display SPI + CS/DC/RESET (MISO shared with touch) | 6 |
| XPT2046 separate chip select | 1 |
| Separate microSD SPI3 (SCK/MOSI/MISO/CS) | 4 |
| MAX98357A I2S (BCLK/WS/DIN) | 3 |
| Two analog joysticks (four ADC axes) | 4 |
| Eighteen individual buttons | 18 |
| **Total before expansion** | **36** |

The display/touch share one SPI MISO net; the SD module remains on its own SPI3 bus as currently configured. Even before allowing for USB, programming, JTAG, strapping pins, and the RGB LED, 36 independent ESP32 GPIO signals exceed the board's exposed usable GPIO budget. Therefore, do not assign all 18 button signals directly to ESP32 pins. A guessed full pin map would collide with peripherals or reserved pins.

## Selected two-PCF8574T arrangement

The user has selected two PCF8574T 8-bit I2C GPIO expanders for sixteen buttons, with the two dedicated volume buttons on direct ESP32 GPIOs:

- PCF8574T #1 P0–P7: UP, DOWN, LEFT, RIGHT, A, B, X, Y.
- PCF8574T #2 P0–P7: L1, L2, R1, R2, L3, R3, START, SELECT.
- Two ESP32 GPIO inputs: VOLUME_DOWN and VOLUME_UP.
- Both expanders share the ESP32's 3.3 V, GND, SDA and SCL. The switches share one common GND rail, with one independent signal wire per button. No row/column matrix is used.
- Set distinct hardware addresses using A0–A2. For PCF8574T, the 7-bit address range is 0x20–0x27; a simple plan is module #1 at 0x20 (A0/A1/A2 low) and module #2 at 0x21 (A0 high, A1/A2 low), subject to the actual board's address jumpers.
- Ensure I2C pull-ups go to 3.3 V, not 5 V. Power both modules at 3.3 V unless their exact board documentation confirms safe logic-level conversion. Configure each quasi-bidirectional port HIGH before reading; a pressed active-low button reads LOW. Polling is sufficient initially; INT is optional.

This reduces the 18 button signal GPIOs to four ESP32 pins total (SDA, SCL, VOL−, VOL+), giving a total of 22 ESP32 GPIO signals for all peripherals:

| Subsystem after expansion | ESP32 GPIO signals |
|---|---:|
| Display SPI + CS/DC/RESET and touch CS | 7 |
| Separate microSD SPI3 | 4 |
| MAX98357A I2S | 3 |
| Four joystick ADC axes | 4 |
| Two PCF8574T I²C lines + two volume inputs | 4 |
| **Total** | **22** |

### Provisional full pin allocation

| Function | GPIO |
|---|---:|
| Display/touch SPI2 SCK, MOSI, MISO | 12, 11, 13 |
| TFT CS, RESET, DC; XPT2046 CS | 10, 8, 9, 7 |
| External SD SPI3 SCK, MOSI, MISO, CS | 38, 40, 39, 21 |
| PCF8574T SDA, SCL | 6, 18 |
| Volume down, volume up | 41, 42 |
| I2S BCLK, WS, DIN | 15, 16, 17 |
| Joystick ADC axes LX, LY, RX, RY | 1, 2, 4, 5 |

This candidate uses GPIO38–GPIO42, which are JTAG-capable; using them for SD and volume signals disables normal JTAG debugging. GPIO6 is reassigned from the optional XPT2046 IRQ to I²C SDA; the touch driver polls, so T_IRQ can remain unconnected. GPIO14 is not visibly available on the pictured carrier and is deliberately not used. This is a proposed allocation, not an instruction to wire immediately: verify the exact carrier header and each module's pin labels, and confirm that JTAG is not needed. Keep `RH_HARDWARE_WIRING_CONFIRMED=0` and all GPIO macros at -1 until that review is complete.
A 4×4 button matrix is an alternative only if the wiring requirement changes: matrix switches do not all share one common ground terminal, so it does not match the requested common-ground wiring. Three cascaded 74HC165 shift registers are another option, but require a separate driver and wiring review.

## Firmware status

The ESP-IDF input adapter now contains a dual-PCF8574T read path and the host mapping test covers all sixteen expander inputs. The two I2C GPIOs and two volume GPIOs remain unassigned (-1), and RH_HARDWARE_WIRING_CONFIRMED remains 0. The driver has not yet been confirmed by a successful build on the latest commit or tested on physical expanders. Do not wire or flash a guessed pin map.

## References

- YD-ESP32-S3 N16R8 user guide pin-header tables: https://www.francescobenignetti.it/wp-content/uploads/2025/02/ESP32-S3-N16R8_User_Guide.pdf
- YD-ESP32-S3 board pinout and peripheral notes: https://github.com/profharris/YD-ESP32-S3_ESP32-S3-WROOM-1_Dev
- MCP23017 datasheet: https://ww1.microchip.com/downloads/en/DeviceDoc/20001952C.pdf
