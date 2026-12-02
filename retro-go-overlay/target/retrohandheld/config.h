#pragma once

#include "driver/spi_master.h"
#include "driver/sdspi_host.h"

/*
 * Compile-only Retro-Go target profile.
 * All GPIOs remain -1 and RH_HARDWARE_WIRING_CONFIRMED stays 0 until the
 * exact ESP32-S3 board, display breakout, SD wiring and amplifier wiring
 * are verified. Do not enable hardware initialization from this profile.
 */
#define RG_TARGET_NAME "RETROHANDHELD-ESP32-S3-CI"

#define RG_SCREEN_DRIVER 2
#define RG_SCREEN_HOST SPI2_HOST
#define RG_SCREEN_SPEED SPI_MASTER_FREQ_40M
#define RG_SCREEN_WIDTH 480
#define RG_SCREEN_HEIGHT 320
#define RG_SCREEN_ROTATE 0
#define RG_SCREEN_VISIBLE_AREA {0, 0, 0, 0}
#define RG_SCREEN_SAFE_AREA {0, 0, 0, 0}
#define RG_SCREEN_MADCTL 0x00

#define RG_STORAGE_ROOT "/sd"
#define RG_STORAGE_SDSPI_HOST SPI3_HOST
#define RG_STORAGE_SDSPI_SPEED SDMMC_FREQ_DEFAULT

#define RG_AUDIO_USE_INT_DAC 0
#define RG_AUDIO_USE_EXT_DAC 1

#define RG_BATTERY_DRIVER 0

#define RH_HARDWARE_WIRING_CONFIRMED 0

/* Display GPIOs: deliberately unassigned. */
#define RG_GPIO_LCD_MISO (-1)
#define RG_GPIO_LCD_MOSI (-1)
#define RG_GPIO_LCD_CLK  (-1)
#define RG_GPIO_LCD_CS   (-1)
#define RG_GPIO_LCD_DC   (-1)
#define RG_GPIO_LCD_RST  (-1)
#define RG_GPIO_LCD_BCKL (-1)

/* microSD GPIOs: deliberately unassigned. */
#define RG_GPIO_SDSPI_MISO (-1)
#define RG_GPIO_SDSPI_MOSI (-1)
#define RG_GPIO_SDSPI_CLK  (-1)
#define RG_GPIO_SDSPI_CS   (-1)

/* Direct 4x4 matrix and dual PS2 joystick inputs: deliberately unassigned.
 * Replace -1 only after checking the exact board/module wiring. Stick centers
 * and inversion flags are starting calibration values, not measured values.
 */
#define RG_GPIO_BTN_ROW0 (-1)
#define RG_GPIO_BTN_ROW1 (-1)
#define RG_GPIO_BTN_ROW2 (-1)
#define RG_GPIO_BTN_ROW3 (-1)
#define RG_GPIO_BTN_COL0 (-1)
#define RG_GPIO_BTN_COL1 (-1)
#define RG_GPIO_BTN_COL2 (-1)
#define RG_GPIO_BTN_COL3 (-1)
#define RG_ADC_JOYSTICK_LX (-1)
#define RG_ADC_JOYSTICK_LY (-1)
#define RG_ADC_JOYSTICK_RX (-1)
#define RG_ADC_JOYSTICK_RY (-1)
/* Independent starting calibration for each stick; measure on hardware. */
#define RH_JOYSTICK_L_CENTER_X 2048
#define RH_JOYSTICK_L_CENTER_Y 2048
#define RH_JOYSTICK_L_DEADZONE 600
#define RH_JOYSTICK_L_INVERT_X 0
#define RH_JOYSTICK_L_INVERT_Y 0
#define RH_JOYSTICK_R_CENTER_X 2048
#define RH_JOYSTICK_R_CENTER_Y 2048
#define RH_JOYSTICK_R_DEADZONE 600
#define RH_JOYSTICK_R_INVERT_X 0
#define RH_JOYSTICK_R_INVERT_Y 0
#define RH_JOYSTICK_DIGITAL_THRESHOLD 8000

/* MAX98357 I2S GPIOs: deliberately unassigned. */
#define RG_GPIO_SND_I2S_BCK  (-1)
#define RG_GPIO_SND_I2S_WS   (-1)
#define RG_GPIO_SND_I2S_DATA (-1)
