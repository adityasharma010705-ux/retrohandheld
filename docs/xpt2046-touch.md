# ILI9488 module and XPT2046 touchscreen pinout

The user's module photograph shows a 14-pin header. The silkscreen labels, read left-to-right in the supplied image, are:

| Header position | Silkscreen | Function |
|---:|---|---|
| 1 | T_IRQ | XPT2046 pen interrupt |
| 2 | T_DO | XPT2046 serial data out (MISO) |
| 3 | T_DIN | XPT2046 serial data in (MOSI) |
| 4 | T_CS | XPT2046 chip select |
| 5 | T_CLK | XPT2046 SPI clock |
| 6 | SDO (MISO) | TFT serial data out |
| 7 | LED | TFT backlight control/supply input (module-specific electrical details still need confirmation) |
| 8 | SCK | TFT SPI clock |
| 9 | SDI (MOSI) | TFT serial data in |
| 10 | DC-A0/RS | TFT data/command |
| 11 | RESET | TFT reset |
| 12 | CS | TFT chip select |
| 13 | GND | Ground |
| 14 | VCC | Module supply input; confirm acceptable voltage from module documentation |

## Shared SPI bus interpretation

The silkscreen identifies separate TFT and touch signal names. The expected shared-bus arrangement is:
- TFT SCK and XPT2046 T_CLK connect to the same SPI clock net.
- TFT SDI (MOSI) and XPT2046 T_DIN connect to the same MOSI net.
- TFT SDO (MISO) and XPT2046 T_DO connect to the same MISO net, if TFT SDO is populated and the module actually routes it.
- TFT CS and touch T_CS must remain separate chip-select signals.
- T_IRQ is a separate optional touch interrupt signal.

This is a functional signal map inferred from the visible labels, not a confirmed schematic or wiring map. Do not assume SDO is connected or required without checking the module. Some ILI9488 boards are write-only or have limitations on SPI readback.

## Driver and safety status

The repository contains:
- A board-neutral XPT2046 12-bit sample core for X/Y/Z1/Z2.
- Median-filtered sampling (1–9 samples).
- Calibrated coordinate mapping with XY swap and axis inversion.
- An ESP-IDF SPI-device adapter that attaches to an already initialized SPI bus.
- Host tests for sample decoding path, pressure indication and coordinate mapping.

Still not confirmed:
- ESP32-S3 board revision and usable GPIOs.
- Actual continuity/routing of shared SPI nets on the TFT module.
- TFT backlight electrical requirements and whether LED is active-high/PWM or needs a transistor.
- Module VCC tolerance.
- Touch IRQ polarity/behavior and calibration bounds/orientation.

No GPIO is assigned. The touch adapter is not instantiated by app_main and touch runtime remains disabled. The photo identifies the header labels, but does not establish safe voltage, pin wiring to the ESP32, or calibrated operation. No hardware has been connected or flashed.

Do not connect VCC/LED or assign GPIOs based only on this image. Confirm the ESP32-S3 board pinout and module electrical specifications first.


## ESP-IDF shared-bus adapter lifecycle

The ESP-IDF adapter attaches the XPT2046 as a separate SPI device on an already initialized bus, so it can share SCLK/MOSI/MISO with the ILI9488 and the separate microSD module. Give it a dedicated, verified TOUCH_CS GPIO. The adapter now validates the SPI host and chip-select GPIO and exposes a detach function; detach the touch device before releasing the shared SPI bus. The touch clock should remain conservative (the board-specific setting is still unassigned) until the actual module has been tested.


## Retro-Go runtime input integration

The custom target now attaches the XPT2046 as a second SPI2 device from the input polling adapter. Retro-Go calls input initialization before display initialization, so the touch adapter deliberately retries attachment during later input polls; it only succeeds once the ILI9488 driver has initialized SPI2. This allows the touch controller to share SCLK/MOSI/MISO while using its own T_CS. For touch reads, set the target's LCD_MISO pin to the verified GPIO carrying XPT2046 T_DO, even if the TFT itself does not use readback. Keep TFT CS and T_CS separate.

Touchscreen input is exposed as virtual controls: the left two-thirds of the screen acts as a four-way virtual stick, and the right third acts as A (upper half) and B (lower half). A three-sample median read is used before coordinate mapping. Calibration bounds, axis swap and inversion are target macros; the checked-in full-range defaults are placeholders, not calibrated values. The touch CS remains -1 and all runtime hardware remains gated off until the complete board wiring is confirmed.

CI now host-tests the touch virtual-control mapping and compiles it into both ESP-IDF target configurations. These tests validate the software mapping only; they do not validate panel pressure thresholds, calibration, SPI signal integrity, or physical touch response.
