#pragma once
// ESP32-S3 N16R8 + 3.5-inch ILI9488 SPI TFT / XPT2046 touch.
// Stage 1 enables only the already-tested display wiring.
// TFT SDO is intentionally not connected; GPIO13 is the shared SPI MISO
// line for the XPT2046 touch controller only.
#define TFT_CS_PIN       10
#define TFT_DC_PIN       9
#define TFT_RST_PIN      8
#define TFT_BL_PIN       -1
#define TFT_SCK_PIN      12
#define TFT_MOSI_PIN     11
#define TFT_MISO_PIN     13
#define TOUCH_CS_PIN     7
#define TOUCH_IRQ_PIN    -1

// SD wiring is recorded but remains disabled during the display-only test.
#define SD_CS_PIN        21
#define SD_SCK_PIN       38
#define SD_MOSI_PIN      40
#define SD_MISO_PIN      39

// All other hardware remains disabled until the next bring-up stage.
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

// TFT_eSPI pin aliases. Keep the TFT bus separate from the SD bus.
#define TFT_MISO TFT_MISO_PIN
#define TFT_MOSI TFT_MOSI_PIN
#define TFT_SCLK TFT_SCK_PIN
#define TFT_CS TFT_CS_PIN
#define TFT_DC TFT_DC_PIN
#define TFT_RST TFT_RST_PIN
#define TOUCH_CS TOUCH_CS_PIN
#define TFT_BL TFT_BL_PIN
