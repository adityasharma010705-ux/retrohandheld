#pragma once
// ESP32-S3 N16R8 / ILI9488 / XPT2046 candidate wiring notes.
// This PlatformIO target is intentionally electrically inert. The separately
// gated ESP-IDF Stage-1 diagnostic owns the reviewed TFT/touch pin setup.
// Do not enable these values here until the hardware profile is approved.

// Candidate TFT wiring (documentation only): CS=10, DC=9, RST=8,
// SCK=12, MOSI=11. TFT SDO remains disconnected.
#define TFT_CS_PIN       -1
#define TFT_DC_PIN       -1
#define TFT_RST_PIN      -1
#define TFT_BL_PIN       -1
#define TFT_SCK_PIN      -1
#define TFT_MOSI_PIN     -1
#define TFT_MISO_PIN     -1
#define TOUCH_CS_PIN     -1
#define TOUCH_IRQ_PIN    -1

// Candidate SD wiring (documentation only): CS=21, SCK=38, MOSI=40, MISO=39.
// SD remains disabled in this PlatformIO diagnostic target.
#define SD_CS_PIN        -1
#define SD_SCK_PIN       -1
#define SD_MOSI_PIN      -1
#define SD_MISO_PIN      -1

// Controls, joysticks and audio remain disabled in this target.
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

// TFT_eSPI aliases remain unassigned in this compile-only target.
#define TFT_MISO TFT_MISO_PIN
#define TFT_MOSI TFT_MOSI_PIN
#define TFT_SCLK TFT_SCK_PIN
#define TFT_CS TFT_CS_PIN
#define TFT_DC TFT_DC_PIN
#define TFT_RST TFT_RST_PIN
#define TOUCH_CS TOUCH_CS_PIN
#define TFT_BL TFT_BL_PIN
