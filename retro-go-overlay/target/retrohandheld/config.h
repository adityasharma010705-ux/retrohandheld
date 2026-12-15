#pragma once
#include "driver/spi_master.h"
#include "driver/adc.h"
#include "driver/sdspi_host.h"

#define RG_TARGET_NAME "RETROHANDHELD-ESP32-S3-N16R8"
#define RG_SCREEN_DRIVER 2
#define RG_SCREEN_HOST SPI2_HOST
#define RG_SCREEN_SPEED SPI_MASTER_FREQ_20M
#define RG_SCREEN_WIDTH 480
#define RG_SCREEN_HEIGHT 320
#define RG_SCREEN_ROTATE 0
#define RG_SCREEN_VISIBLE_AREA {0,0,0,0}
#define RG_SCREEN_SAFE_AREA {0,0,0,0}
#define RG_SCREEN_MADCTL 0x28
#define RG_STORAGE_ROOT "/sd"
#define RG_STORAGE_SDSPI_HOST SPI3_HOST
#define RG_STORAGE_SDSPI_SPEED SDMMC_FREQ_DEFAULT
#define RG_AUDIO_USE_INT_DAC 0
#define RG_AUDIO_USE_EXT_DAC 1
#define RG_BATTERY_DRIVER 0

#define RG_RECOVERY_BTN RG_KEY_MENU

/*
 * Compile-only profile. Physical GPIO routing, panel interface and touch
 * controller identity are not approved. Keep every peripheral pin unassigned
 * and every hardware runtime/test gate disabled until verified bring-up.
 */
#define RH_DISPLAY_TEST_ONLY 0
#define RH_HARDWARE_WIRING_CONFIRMED 0
#define RH_DISPLAY_TEST_CLOCK_HZ 1000000
#define RH_DISPLAY_MAX_TRANSFER_BYTES 4092

#define RG_GPIO_LCD_MISO (-1)
#define RG_GPIO_LCD_MOSI (-1)
#define RG_GPIO_LCD_CLK (-1)
#define RG_GPIO_LCD_CS (-1)
#define RG_GPIO_LCD_DC (-1)
#define RG_GPIO_LCD_RST (-1)
#define RH_TOUCH_TEST_ONLY 0
#define RH_TOUCH_ONLY_TEST 0
#define RG_GPIO_TOUCH_CS (-1)
#define RG_TOUCH_CLOCK_HZ 1000000
#define RG_TOUCH_RAW_X_MIN 0
#define RG_TOUCH_RAW_X_MAX 4095
#define RG_TOUCH_RAW_Y_MIN 0
#define RG_TOUCH_RAW_Y_MAX 4095
#define RG_TOUCH_SWAP_XY 0
#define RG_TOUCH_INVERT_X 0
#define RG_TOUCH_INVERT_Y 0
#define RG_GPIO_LCD_BCKL (-1)

#define RG_GPIO_SDSPI_MISO (-1)
#define RG_GPIO_SDSPI_MOSI (-1)
#define RG_GPIO_SDSPI_CLK (-1)
#define RG_GPIO_SDSPI_CS (-1)

#define RG_GPIO_PCF8574_SDA (-1)
#define RG_GPIO_PCF8574_SCL (-1)
#define RG_PCF8574_I2C_PORT I2C_NUM_0
#define RG_PCF8574_CLOCK_HZ 100000
#define RG_PCF8574_ADDR_1 0x20
#define RG_PCF8574_ADDR_2 0x21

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
#define RG_GPIO_BTN_L3 (-1)
#define RG_GPIO_BTN_R3 (-1)
#define RG_GPIO_BTN_START (-1)
#define RG_GPIO_BTN_SELECT (-1)
#define RG_GPIO_BTN_VOLUME_DOWN (-1)
#define RG_GPIO_BTN_VOLUME_UP (-1)

#define RG_ADC_JOYSTICK_LX ((adc1_channel_t)-1)
#define RG_ADC_JOYSTICK_LY ((adc1_channel_t)-1)
#define RG_ADC_JOYSTICK_RX ((adc1_channel_t)-1)
#define RG_ADC_JOYSTICK_RY ((adc1_channel_t)-1)
#define RG_GPIO_JOYSTICK_L_SW (-1)
#define RG_GPIO_JOYSTICK_R_SW (-1)
#define RH_JOYSTICK_L_CENTER_X 2048
#define RH_JOYSTICK_L_CENTER_Y 2048
#define RH_JOYSTICK_L_DEADZONE 80
#define RH_JOYSTICK_L_INVERT_X 0
#define RH_JOYSTICK_L_INVERT_Y 0
#define RH_JOYSTICK_R_CENTER_X 2048
#define RH_JOYSTICK_R_CENTER_Y 2048
#define RH_JOYSTICK_R_DEADZONE 80
#define RH_JOYSTICK_R_INVERT_X 0
#define RH_JOYSTICK_R_INVERT_Y 0
#define RH_JOYSTICK_DIGITAL_THRESHOLD 6000

#define RG_GPIO_SND_I2S_BCK (-1)
#define RG_GPIO_SND_I2S_WS (-1)
#define RG_GPIO_SND_I2S_DATA (-1)
