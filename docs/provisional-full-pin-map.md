# Provisional complete GPIO allocation

**Status: proposed only — not enabled in firmware.** This map consolidates the current project wiring plan against the published YD-ESP32-S3 header pinout. It is not confirmation of the user's individual board revision, display breakout wiring, or SD-module electrical design. Keep every target GPIO macro at `-1` and `RH_HARDWARE_WIRING_CONFIRMED=0` until the physical assembly is inspected and the JTAG trade-off is accepted.

## Board photo review

- [x] Board marking visibly identifies an ESP32-S3-N16R8 module on a dual-USB development board.
- [x] Candidate GPIO labels used below (including 1, 2, 4–18, 21, and 38–40) are visible on the supplied board photo.
- [ ] Confirm the board manufacturer/revision or schematic; the photo alone cannot establish internal routing or electrical characteristics.
- [ ] Confirm GPIO38 is usable as a normal GPIO on this exact carrier and accept loss of external JTAG access on GPIO39/40 for SD SPI.

## Candidate signal map

| Peripheral | Signal | Candidate ESP32-S3 pin | Notes |
|---|---|---:|---|
| ILI9488 SPI2 | SCK | GPIO12 | Display SPI clock |
| ILI9488 SPI2 | MOSI / SDI | GPIO11 | Display data |
| ILI9488 SPI2 | MISO / SDO | GPIO13 | Also routes XPT2046 T_DO |
| ILI9488 | CS | GPIO10 | Dedicated display chip select |
| ILI9488 | DC | GPIO9 | Data/command |
| ILI9488 | RESET | GPIO8 | Display reset |
| ILI9488 | Backlight | 3V3 | Only if module backlight input is confirmed 3.3-V compatible |
| XPT2046 | T_CS | GPIO7 | Shares SPI2 clock/MOSI/MISO; separate chip select; T_IRQ unused |
| External microSD SPI3 | SCK | GPIO38 | Dedicated storage host |
| External microSD SPI3 | MOSI | GPIO40 | Dedicated storage host |
| External microSD SPI3 | MISO | GPIO39 | Dedicated storage host |
| External microSD SPI3 | CS | GPIO21 | Dedicated chip select |
| PCF8574T I2C | SDA | GPIO14 | User confirmed GPIO14 exists on their board; still check exact header/revision |
| PCF8574T I2C | SCL | GPIO18 | Shared by both expanders |
| Volume buttons | VOL− | GPIO6 | Direct active-low input |
| Volume buttons | VOL+ | GPIO47 | Direct active-low input |
| Left joystick | X | GPIO1 / ADC1_CH0 | Firmware macro takes ADC channel number 0, not GPIO number 1 |
| Left joystick | Y | GPIO2 / ADC1_CH1 | Firmware macro takes ADC channel number 1, not GPIO number 2 |
| Right joystick | X | GPIO4 / ADC1_CH3 | Firmware macro takes ADC channel number 3, not GPIO number 4 |
| Right joystick | Y | GPIO5 / ADC1_CH4 | Firmware macro takes ADC channel number 4, not GPIO number 5 |
| MAX98357A I2S | BCLK | GPIO15 | I2S clock |
| MAX98357A I2S | WS / LRC | GPIO16 | I2S word select |
| MAX98357A I2S | DIN | GPIO17 | ESP32 data output to amplifier |

## PCF8574T button allocation

Both expanders share GPIO14 SDA, GPIO18 SCL, 3V3 and GND. Use distinct A0–A2 straps for 7-bit addresses 0x20 and 0x21. Verify that the breakout pull-ups go to 3.3 V.

| Expander | Pin | Button |
|---|---|---|
| 0x20 | P0–P7 | UP, DOWN, LEFT, RIGHT, A, B, X, Y |
| 0x21 | P0–P7 | L1, L2, R1, R2, L3, R3, START, SELECT |

Each switch connects its assigned port to common GND. VOL− and VOL+ are separate direct GPIO inputs, not expander inputs.

## Board constraints and unresolved checks

- GPIO19/20 are native USB D−/D+; do not reuse if USB flashing/serial is required.
- GPIO43/44 are UART0 TX/RX; avoid reusing if UART logging/programming is required.
- GPIO35–37 are associated with the N16R8 octal PSRAM interface; do not allocate them.
- GPIO45/46 have boot/strapping or special-use constraints; avoid them in this candidate map.
- GPIO39 and GPIO40 are JTAG MTCK/MTDO functions on the published board pinout. This SD assignment consumes two JTAG signals; external JTAG debugging will be unavailable in this arrangement unless the SD pin plan is changed.
- GPIO38 has an FSPIWP alternate function on the chip pinout. Confirm the N16R8 module/carrier routes it as a usable header GPIO and does not reserve it.
- The GPIO-to-ADC mapping above is for ESP32-S3 ADC1. Confirm joystick output voltage remains within the ESP32-S3 ADC input range.
- Confirm the exact ILI9488 breakout pin labels, touch controller wiring, SD module level shifter/buffer and supply requirements, MAX98357A supply and speaker impedance.
- Check every proposed pin for collisions with carrier-level circuitry and the exact module revision before wiring.

## Firmware activation gate

The candidate map is intentionally not copied into `config.h`. That file keeps all peripheral GPIO macros at `-1`, and `RH_HARDWARE_WIRING_CONFIRMED` remains zero. The gate must only be changed after the complete assembled wiring is physically checked. A compile or host test cannot verify electrical compatibility, display operation, touch calibration, SD mounting, button behavior, joystick calibration, or speaker output.
