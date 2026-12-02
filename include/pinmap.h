#pragma once
// YD-ESP32-S3 N16R8 + 3.5-inch SPI TFT 480x320 V1.0.
// GPIOs intentionally remain unassigned until the exact board/module wiring
// and electrical requirements are verified on the physical hardware.
// Do not flash or connect power based on candidate pin guesses.
#define TFT_CS_PIN       -1
#define TFT_DC_PIN       -1
#define TFT_RST_PIN      -1
#define TFT_BL_PIN       -1
#define SD_CS_PIN        -1
#define SD_SCK_PIN       -1
#define SD_MOSI_PIN      -1
#define SD_MISO_PIN      -1
#define TOUCH_CS_PIN     -1
#define TOUCH_IRQ_PIN    -1
#define JOY_L_X_PIN      -1
#define JOY_L_Y_PIN      -1
#define JOY_R_X_PIN      -1
#define JOY_R_Y_PIN      -1
#define BTN_ROW0_PIN     -1
#define BTN_ROW1_PIN     -1
#define BTN_ROW2_PIN     -1
#define BTN_ROW3_PIN     -1
#define BTN_COL0_PIN     -1
#define BTN_COL1_PIN     -1
#define BTN_COL2_PIN     -1
#define BTN_COL3_PIN     -1
#define I2S_BCLK_PIN     -1
#define I2S_LRCLK_PIN    -1
#define I2S_DOUT_PIN     -1

// TFT_eSPI aliases; these remain inactive while the pins above are unassigned.
#define TFT_MISO SD_MISO_PIN
#define TFT_MOSI SD_MOSI_PIN
#define TFT_SCLK SD_SCK_PIN
#define TFT_CS TFT_CS_PIN
#define TFT_DC TFT_DC_PIN
#define TFT_RST TFT_RST_PIN
#define TOUCH_CS TOUCH_CS_PIN
#define TFT_BL TFT_BL_PIN
