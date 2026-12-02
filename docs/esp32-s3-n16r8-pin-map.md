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
| MCP23017 SDA | 38 | I2C data |
| MCP23017 SCL | 39 | I2C clock |
| External microSD CS | 21 | Only if a separate microSD module is used; SPI clock/data shared above |

## Button expander allocation

Use one MCP23017 16-bit I2C GPIO expander at address 0x20 (A0/A1/A2 grounded), powered at 3.3 V, to avoid exhausting ESP32 GPIOs. Configure all button inputs with pull-ups; switches connect the input to GND (active-low).

| MCP23017 pin | Button |
|---|---|
| GPA0 | D-pad Up |
| GPA1 | D-pad Down |
| GPA2 | D-pad Left |
| GPA3 | D-pad Right |
| GPA4 | Action 1 (A) |
| GPA5 | Action 2 (B) |
| GPA6 | Action 3 (X) |
| GPA7 | Action 4 (Y) |
| GPB0 | L1 |
| GPB1 | L2 |
| GPB2 | R1 |
| GPB3 | R2 |
| GPB4 | Left joystick press |
| GPB5 | Right joystick press |
| GPB6 | Start |
| GPB7 | Select |

MCP23017 INT output is optional and is not assigned yet; firmware can poll over I2C initially.

## microSD alternatives

- Separate SPI microSD module: share GPIO12/11/13 and use GPIO21 as SD_CS.
- microSD socket integrated into the TFT PCB: the supplied 14-pin header photo does not show an SD_CS pin. Do not assume the SD socket is wired to the header or assign GPIO21 until a clear photo of the full display PCB (front and back) or its schematic identifies SD_CS and any shared SPI wiring.
- If no microSD hardware is present, leave storage unassigned until a module is selected.

## Electrical and validation warnings

1. ESP32 GPIO is 3.3 V logic and is not 5 V tolerant. Do not feed 5 V into any GPIO or ADC input.
2. Power each PS2 joystick module from 3.3 V; confirm its analog outputs stay within 0–3.3 V before connecting to ADC pins.
3. Do not assume the TFT VCC pin accepts 5 V. Confirm the exact module's regulator/logic-level circuitry before powering it.
4. Do not connect TFT LED/backlight directly to a GPIO until its current and polarity are known. Use the module's specified supply/driver.
5. Power the MAX98357 from the supply recommended for its breakout. Connect speaker only to the amplifier's differential speaker outputs, never to ESP32 GPIO or GND.
6. MCP23017 breakout must use 3.3 V logic/pull-ups; a board with pull-ups to 5 V must be modified or replaced.
7. Confirm the board's exact header pin labels against the physical board before wiring. The photograph is slightly blurred, and GPIO14 is not visible on the carrier header.
8. This is a planning document, not a validated electrical schematic. No GPIO assignments are active in firmware, no hardware is tested, and no flash-ready hardware build is claimed.

## Next hardware evidence needed

A clear photo of the complete TFT PCB front and back is needed to determine whether the microSD socket exists and how it is wired. Confirm the MAX98357 breakout and MCP23017 module supply/logic voltage before powering them.
