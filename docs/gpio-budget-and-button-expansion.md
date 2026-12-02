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
| **Total** | **36** |

The display/touch share one SPI MISO net; the SD module remains on its own SPI3 bus as currently configured. Even before allowing for USB, programming, JTAG, strapping pins, and the RGB LED, 36 independent ESP32 GPIO signals exceed the board's exposed usable GPIO budget. Therefore, do not assign all 18 button signals directly to ESP32 pins. A guessed full pin map would collide with peripherals or reserved pins.

## Selected one-PCF8574 arrangement

The user selected one PCF8574 plus ten direct ESP32 button inputs:

- PCF8574 P0–P7: UP, DOWN, LEFT, RIGHT, A, B, X, Y.
- Ten direct ESP32 inputs: L1, L2, R1, R2, L3, R3, START, SELECT, VOLUME_DOWN, VOLUME_UP.
- One shared button GND rail connects to PCF8574 GND and ESP32 GND. Each switch has its own signal wire; no row/column matrix is used.
- Power the PCF8574 module from 3.3 V unless the exact module documentation proves its I2C pull-ups are level-safe. SDA/SCL must be pulled up to 3.3 V, not 5 V. Select and document a unique I2C address using A0–A2 (commonly 0x20 when all are low).
- Configure each quasi-bidirectional PCF8574 pin HIGH before reading; a pressed active-low button reads LOW. Polling is sufficient initially; INT is optional.

**GPIO feasibility is not yet established.** The ten direct button inputs must fit alongside the currently planned display, touch, separate SD SPI3, I2S audio, and four joystick ADC signals. The existing candidate map leaves SD SPI3 clock/data pins unassigned and does not prove that ten safe GPIOs remain. Do not enable the expander or direct-button runtime, and do not wire a guessed pin map, until the exact board-header allocation is reconciled. If the budget does not fit, the user will need another expander/shift-register or a peripheral-bus redesign.

A 4×4 button matrix is an alternative only if the wiring requirement changes: matrix switches do not all share one common ground terminal, so it does not match the requested common-ground wiring. Three cascaded 74HC165 shift registers are another option, but require a separate driver and wiring review.

## Firmware status

The current direct-button ESP-IDF driver still models all eighteen buttons as individual ESP32 GPIOs, but every button GPIO remains -1 and RH_HARDWARE_WIRING_CONFIRMED remains 0. The optional MCP23017 implementation has not been enabled or claimed complete. Do not wire or flash a guessed pin map.

## References

- YD-ESP32-S3 N16R8 user guide pin-header tables: https://www.francescobenignetti.it/wp-content/uploads/2025/02/ESP32-S3-N16R8_User_Guide.pdf
- YD-ESP32-S3 board pinout and peripheral notes: https://github.com/profharris/YD-ESP32-S3_ESP32-S3-WROOM-1_Dev
- MCP23017 datasheet: https://ww1.microchip.com/downloads/en/DeviceDoc/20001952C.pdf
