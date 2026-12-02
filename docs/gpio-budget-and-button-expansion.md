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

## Recommended way to preserve the user's button wiring

Use one MCP23017 16-bit I2C GPIO expander for sixteen buttons, and keep the two dedicated volume buttons on direct ESP32 GPIOs:

- MCP23017 GPA0–GPA7 and GPB0–GPB7: UP, DOWN, LEFT, RIGHT, A, B, X, Y, L1, L2, R1, R2, L3, R3, START, SELECT.
- Two ESP32 GPIO inputs: VOLUME_DOWN and VOLUME_UP.
- One shared button GND rail connects to MCP23017 GND and ESP32 GND.
- Each button still has its own independent signal wire to its own expander input or direct ESP32 input. No row/column matrix is required.
- MCP23017 VDD must use 3.3 V, with SDA/SCL pull-ups to 3.3 V. Set its address pins to a documented unique address (for example 0x20). Add local decoupling per the chip datasheet.
- Poll the expander over I2C initially; its INT output is optional and can be left unused until the runtime is stable.

This reduces the controller GPIO demand from 18 to four ESP32 pins total (SDA, SCL, VOL−, VOL+), while preserving the common-ground, one-signal-per-button arrangement. It introduces one additional hardware component that must be confirmed before firmware enables the expander.

A 4×4 button matrix is an alternative only if the wiring requirement changes: matrix switches do not all share one common ground terminal, so it does not match the requested common-ground wiring. Three cascaded 74HC165 shift registers are another option, but require a separate driver and wiring review.

## Firmware status

The current direct-button ESP-IDF driver still models all eighteen buttons as individual ESP32 GPIOs, but every button GPIO remains -1 and RH_HARDWARE_WIRING_CONFIRMED remains 0. The optional MCP23017 implementation has not been enabled or claimed complete. Do not wire or flash a guessed pin map.

## References

- YD-ESP32-S3 N16R8 user guide pin-header tables: https://www.francescobenignetti.it/wp-content/uploads/2025/02/ESP32-S3-N16R8_User_Guide.pdf
- YD-ESP32-S3 board pinout and peripheral notes: https://github.com/profharris/YD-ESP32-S3_ESP32-S3-WROOM-1_Dev
- MCP23017 datasheet: https://ww1.microchip.com/downloads/en/DeviceDoc/20001952C.pdf
