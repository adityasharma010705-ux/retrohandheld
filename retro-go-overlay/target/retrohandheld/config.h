#pragma once
#include "driver/spi_master.h"
#include "driver/adc.h"
#include "driver/sdspi_host.h"

#define RG_TARGET_NAME "RETROHANDHELD-ESP32-S3-N16R8"
#define RG_SCREEN_DRIVER 2
#define RG_SCREEN_HOST SPI2_HOST
#define RG_SCREEN_SPEED SPI_MASTER_FREQ_40M
#define RG_SCREEN_WIDTH 480
#define RG_SCREEN_HEIGHT 320
#define RG_SCREEN_ROTATE 0
#define RG_SCREEN_VISIBLE_AREA {0,0,0,0}
#define RG_SCREEN_SAFE_AREA {0,0,0,0}
#define RG_SCREEN_MADCTL 0x28
/* Games normally redraw most of the viewport each frame. Skip per-line
 * checksum hashing on this SPI target to reduce CPU work in the render task;
 * unchanged lines will be resent, so benchmark battery/thermal impact on-device. */
#define RG_SCREEN_PARTIAL_UPDATES 0
#define RG_STORAGE_ROOT "/sd"
#define RG_STORAGE_SDSPI_HOST SPI3_HOST
#define RG_STORAGE_SDSPI_SPEED SDMMC_FREQ_DEFAULT
#define RG_AUDIO_USE_INT_DAC 0
#define RG_AUDIO_USE_EXT_DAC 1
#define RG_BATTERY_DRIVER 0

/* Only holding Back/Menu at power-on should enter recovery; other controls may be at rest imperfectly. */
#define RG_RECOVERY_BTN RG_KEY_MENU

/* Candidate pin map only. Do not initialize peripherals until physical wiring is verified. */
#define RH_DISPLAY_TEST_ONLY 0
#define RH_HARDWARE_WIRING_CONFIRMED 1
#define RH_DISPLAY_TEST_CLOCK_HZ 20000000
#define RH_DISPLAY_MAX_TRANSFER_BYTES 16384 /* maximum configured DMA transfer; 5,461 RGB666 pixels */

/* ILI9488: display SDO/MISO intentionally disconnected. */
#define RG_GPIO_LCD_MISO 13 /* XPT2046 T_DO; TFT SDO itself remains disconnected. */
#define RG_GPIO_LCD_MOSI 11
#define RG_GPIO_LCD_CLK 12
#define RG_GPIO_LCD_CS 10
#define RG_GPIO_LCD_DC 9
#define RG_GPIO_LCD_RST 8
#define RH_TOUCH_TEST_ONLY 0
#define RH_TOUCH_ONLY_TEST 0
#define RG_GPIO_TOUCH_CS 7 /* XPT2046 T_CS; shares SPI2 clock/MOSI/MISO with ILI9488. */
#define RG_TOUCH_CLOCK_HZ 1000000 /* Conservative XPT2046 SPI clock. */
#define RG_TOUCH_RAW_X_MIN 0
#define RG_TOUCH_RAW_X_MAX 4095
#define RG_TOUCH_RAW_Y_MIN 0
#define RG_TOUCH_RAW_Y_MAX 4095
#define RG_TOUCH_SWAP_XY 0
#define RG_TOUCH_INVERT_X 1
#define RG_TOUCH_INVERT_Y 1
#define RG_GPIO_LCD_BCKL (-1) /* backlight remains module-powered */

/* Separate microSD module, SPI3. User reports this 5V-regulator module was tested successfully. */
#define RG_GPIO_SDSPI_MISO 39
#define RG_GPIO_SDSPI_MOSI 40
#define RG_GPIO_SDSPI_CLK 38
#define RG_GPIO_SDSPI_CS 41

/* Dual PCF8574T expanders, active-low buttons. */
#define RG_GPIO_PCF8574_SDA 6
#define RG_GPIO_PCF8574_SCL 21
#define RG_PCF8574_I2C_PORT I2C_NUM_0
#define RG_PCF8574_CLOCK_HZ 100000
#define RG_PCF8574_ADDR_1 0x20
#define RG_PCF8574_ADDR_2 0x21

/* All digital action buttons are on the PCF8574 expanders. */
#define RG_GPIO_BTN_UP (-1)
#define RG_GPIO_BTN_DOWN (-1)
#define RG_GPIO_BTN_LEFT (-1)
#define RG_GPIO_BTN_RIGHT (-1)
#define RG_GPIO_BTN_A (-1)
#define RG_GPIO_BTN_B (-1)
#define RG_GPIO_BTN_X (-1)
#define RG_GPIO_BTN_Y (-1)
#define RG_GPIO_BTN_L1 (-1)
#define RG_GPIO_BTN_L2 (-1)
#define RG_GPIO_BTN_R1 (-1)
#define RG_GPIO_BTN_R2 (-1)
#define RG_GPIO_BTN_L3 (-1) /* L3 is read through joystick switch GPIO14. */
#define RG_GPIO_BTN_R3 (-1) /* R3 is read through joystick switch GPIO15. */
#define RG_GPIO_BTN_START (-1)
#define RG_GPIO_BTN_SELECT (-1)
#define RG_GPIO_BTN_VOLUME_DOWN (-1)
#define RG_GPIO_BTN_VOLUME_UP (-1)

/* Controller calibration mirrors the user's working ArduinoDroid sketch. */
/* ESP32-S3 ADC1 channels: GPIO1=CH0, GPIO2=CH1, GPIO4=CH3, GPIO5=CH4. */
#define RG_ADC_JOYSTICK_LX ADC_CHANNEL_0
#define RG_ADC_JOYSTICK_LY ADC_CHANNEL_1
#define RG_ADC_JOYSTICK_RX ADC_CHANNEL_3
#define RG_ADC_JOYSTICK_RY ADC_CHANNEL_4
#define RG_GPIO_JOYSTICK_L_SW 14
#define RG_GPIO_JOYSTICK_R_SW 15
#define RH_JOYSTICK_L_CENTER_X 2048
#define RH_JOYSTICK_L_CENTER_Y 2048
#define RH_JOYSTICK_L_DEADZONE 250
#define RH_JOYSTICK_L_INVERT_X 1
#define RH_JOYSTICK_L_INVERT_Y 1
#define RH_JOYSTICK_R_CENTER_X 2048
#define RH_JOYSTICK_R_CENTER_Y 2048
#define RH_JOYSTICK_R_DEADZONE 250
#define RH_JOYSTICK_R_INVERT_X 0
#define RH_JOYSTICK_R_INVERT_Y 0
#define RH_JOYSTICK_DIGITAL_THRESHOLD 1200 /* lower threshold: register stick direction with less travel */

/* One 10 ms sample is enough for responsive physical controls on the PCF8574 banks. */
#define RG_GAMEPAD_DEBOUNCE_PRESS 2
#define RG_GAMEPAD_DEBOUNCE_RELEASE 2

/* MAX98357A I2S amplifier. */
#define RG_GPIO_SND_I2S_BCK 16
#define RG_GPIO_SND_I2S_WS 17
#define RG_GPIO_SND_I2S_DATA 18
