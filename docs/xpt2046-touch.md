# XPT2046 resistive touchscreen integration

The touchscreen controller has been identified as **XPT2046**. The project now contains:
- A board-neutral 12-bit X/Y/Z1/Z2 sampling core.
- A median-filtered sampling API (1–9 samples).
- Calibrated coordinate mapping with XY swap and independent axis inversion.
- An ESP-IDF SPI-device adapter that attaches to an already initialized SPI bus.
- Host tests for raw sampling, pressure indication and coordinate mapping.

## Expected signal roles

| XPT2046 signal | Function |
|---|---|
| T_CLK | SPI clock (can share the display SPI clock) |
| T_DIN | Controller MOSI |
| T_DO | Controller MISO |
| T_CS | Dedicated touch chip select |
| T_IRQ | Optional pen interrupt |

The touch controller generally shares SCK/MOSI/MISO with the TFT but needs its own chip-select. The exact connector labels and whether the display module routes these signals to the ESP32 must be checked on the user's module.

## Safety and current state

- XPT2046 is identified; the exact breakout wiring is not yet confirmed.
- No touch GPIO is assigned. TOUCH_CS_PIN and TOUCH_IRQ_PIN remain -1.
- The ESP-IDF adapter rejects a negative chip-select and is not instantiated by app_main.
- Touch runtime remains disabled until the board/display pinout is checked.
- Calibration bounds and axis orientation must be measured on the actual panel.
- This driver has only compile/host-test coverage; no physical touchscreen test has been performed.

Do not flash or connect based on guessed pins. Confirm the TFT module pin labels and board revision first.
