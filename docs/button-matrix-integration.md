# 4x4 button matrix integration

The firmware now has a configurable ESP-IDF GPIO adapter in `button_matrix_espidf.c/.h`. It wraps the existing board-neutral scanner and accepts four row GPIOs and four column GPIOs from the caller. No board pin assignments are embedded.

## Scan electrical behavior

- Rows are configured as outputs and idle high.
- Columns are configured as inputs with internal pull-ups.
- During a scan, one row is driven low and the four columns are sampled.
- A pressed key is reported when its column reads low.
- The adapter allows only eight distinct GPIOs and validates the GPIO range.

This scan polarity assumes each switch diode is oriented to conduct from its column toward its selected row (column side/anode toward the pulled-up column; row side/cathode toward the driven-low row). Verify the diode markings and matrix wiring before using it. If the physical diode orientation differs, the scan polarity must be changed.

## Safety

The pin arrays must be supplied only after checking the exact ESP32-S3 N16R8 board pinout. Avoid GPIOs reserved by octal PSRAM, USB, boot strapping, or board-specific peripherals. The adapter is compiled as firmware code but is not called by `app_main` yet, and no physical matrix test has been performed.
