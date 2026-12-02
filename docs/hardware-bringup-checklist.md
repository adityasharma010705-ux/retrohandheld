# Hardware bring-up and release checklist

This checklist is the final boundary between the compile-tested software scaffold and a hardware-tested handheld. Do not enable `RH_HARDWARE_WIRING_CONFIRMED` or flash a GPIO-enabled build until the board and every peripheral connection have been checked.

## 1. Verify the exact hardware

- [ ] Photograph/read the exact ESP32-S3 carrier silkscreen and header pin labels.
- [ ] Confirm the module is the N16R8 variant and verify flash/PSRAM configuration.
- [ ] Confirm the display controller is ILI9488 and touch controller is XPT2046.
- [ ] Confirm the separate microSD breakout's VCC range, regulator, level shifter/buffer, and signal direction.
- [ ] Confirm the MAX98357A breakout supply and speaker impedance.
- [ ] Confirm all modules use compatible 3.3 V logic; never apply 5 V to ESP32-S3 GPIO.

## 2. Approve the complete GPIO map

- [ ] Check every signal against the exact carrier schematic/pinout, not a generic ESP32-S3 pin list.
- [ ] Check strapping pins, USB pins, UART pins, flash/PSRAM reservations, onboard peripherals, and JTAG use.
- [ ] The current proposed map uses GPIO39 (MTCK) and GPIO40 (MTDO) for external SD SPI; these consume two JTAG signals. GPIO38 has an FSPIWP alternate function and must also be confirmed usable on the exact N16R8 carrier.
- [ ] Confirm GPIO14 is physically present on the user's carrier before using it for I2C SDA.
- [ ] Check for duplicate GPIO assignments across TFT, touch, SD, I2C, volume, ADC, and I2S.
- [ ] Record the final map in `retro-go-overlay/target/retrohandheld/config.h` and the wiring documentation.
- [ ] Keep every unverified macro at `-1`; do not remove the runtime gate early.

## 3. Power-off wiring inspection

- [ ] Disconnect USB and all external power before wiring.
- [ ] Wire the ILI9488 on SPI2; verify CS, DC, reset, MOSI, SCK, MISO, and backlight polarity.
- [ ] Wire XPT2046 to the intended SPI2 signals; connect T_DO to the shared MISO line and use a separate CS.
- [ ] Wire the external microSD module on SPI3; leave the display PCB's built-in SD socket unused.
- [ ] Wire both PCF8574T modules to common SDA/SCL, 3.3 V and GND. Strap addresses to 0x20 and 0x21.
- [ ] Wire each button from its assigned P0–P7 input to common GND. Confirm the expander pull-ups go to 3.3 V.
- [ ] Wire VOL− and VOL+ as separate active-low GPIO inputs with common GND.
- [ ] Wire four joystick analog outputs to distinct, verified ADC1-capable inputs; verify output voltage never exceeds the ADC supply range.
- [ ] Wire MAX98357A BCLK, WS/LRC and DIN, plus supply/GND and speaker.
- [ ] Check continuity, shorts between 3.3 V and GND, and absence of 5 V on GPIO signals.

## 4. Staged firmware validation

- [ ] Build and flash a display-only diagnostic first. Confirm ILI9488 colors, orientation, reset and backlight.
- [ ] Add XPT2046 and calibrate raw X/Y bounds, axis swap and inversion. Confirm touch coordinates at all four corners.
- [ ] Test the external microSD card read-only first. Confirm the card mounts at `/sd`; do not format automatically.
- [ ] Confirm the ROM directory scan sees only legally obtained ROM files in `/sd/roms`.
- [ ] Test PCF8574T address acknowledgement and released-high readings before connecting all buttons.
- [ ] Test each of the sixteen buttons independently, then combinations, both banks, and a disconnected/failing bank.
- [ ] Test VOL−/VOL+ debounce and volume limits.
- [ ] Calibrate each joystick center, direction, dead-zone and inversion independently.
- [ ] Test MAX98357A output at low volume first; check for clipping, noise, heating and speaker compatibility.
- [ ] Test launcher navigation, game launch, return/reboot to launcher, ROM loading, saves and save states.
- [ ] Test cold boot and repeated restart cycles; check logs for I2C/SPI/SD/audio errors and memory stability.

## 5. Release criteria

- [ ] Full GitHub Actions run passes on the exact final commit.
- [ ] Exact board GPIO map and module revisions are documented.
- [ ] Physical display, touch, SD, both expander banks, volume keys, both joysticks and audio pass staged tests.
- [ ] Launcher-to-game and game-to-launcher flow is demonstrated on the physical device.
- [ ] Final firmware manifest records commit SHA, build result and binary SHA-256.
- [ ] Update `retro-go-overlay/firmware-status.json` only with tests actually performed.

A successful host test or ESP-IDF compile is not a physical hardware test. Until every required item above is complete, the firmware remains a software scaffold and must not be described as a playable or flash-ready release.
