#pragma once
// Display-only GPIO map for the photographed 3.5-inch SPI TFT (480x320 V1.0)
// and YD-ESP32-S3 N16R8 board pinout supplied by the user.
// Candidate wiring: CS=10, DC=9, RST=8, MOSI=11, SCK=12, MISO=13.
// This is a compile-time pin assignment, NOT proof of physical wiring.
// Keep USB unplugged until wiring is checked. Do not connect LED/backlight
// until its electrical requirements are confirmed.
#define TFT_CS_PIN       10
#define TFT_DC_PIN        9
#define TFT_RST_PIN       8
#define TFT_BL_PIN       -1
#define SD_CS_PIN        -1
#define SD_SCK_PIN       12
#define SD_MOSI_PIN      11
#define SD_MISO_PIN      13
#define I2C_SDA_PIN      -1
#define I2C_SCL_PIN      -1
#define TOUCH_CS_PIN     -1
#define TOUCH_IRQ_PIN    -1
#define JOY_L_X_PIN      -1
#define JOY_L_Y_PIN      -1
#define JOY_R_X_PIN      -1
#define JOY_R_Y_PIN      -1
#define I2S_BCLK_PIN     -1
#define I2S_LRCLK_PIN    -1
#define I2S_DOUT_PIN     -1

// PCF8574 address is determined by A0-A2 straps; common range 0x20-0x27.
#define PCF8574_ADDR -1  // Unconfirmed address; keep expander disabled until verified.

// TFT_eSPI setup aliases. These are consumed by the library's user setup.
#define TFT_MISO SD_MISO_PIN
#define TFT_MOSI SD_MOSI_PIN
#define TFT_SCLK SD_SCK_PIN
#define TFT_CS TFT_CS_PIN
#define TFT_DC TFT_DC_PIN
#define TFT_RST TFT_RST_PIN
#define TOUCH_CS TOUCH_CS_PIN
#define TFT_BL TFT_BL_PIN
