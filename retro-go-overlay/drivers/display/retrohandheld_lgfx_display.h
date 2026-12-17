#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_attr.h"
#include "retrohandheld_lgfx.h"

#ifndef RH_HARDWARE_WIRING_CONFIRMED
#define RH_HARDWARE_WIRING_CONFIRMED 0
#endif

/* rg_display.c defines LCD_BUFFER_LENGTH before including this driver.
 * Retro-Go writes RGB565 pixels here; LovyanGFX handles RGB666 SPI output. */
static DMA_ATTR uint16_t rh_lgfx_line_buffer[LCD_BUFFER_LENGTH];
static bool rh_lgfx_ready;

static void lcd_init(void)
{
    rh_lgfx_ready = false;
#if RH_HARDWARE_WIRING_CONFIRMED
    const esp_err_t result = rh_lgfx_init();
    if (result != ESP_OK) {
        RG_LOGE("LovyanGFX ILI9488 initialization failed: %s", esp_err_to_name(result));
        return;
    }
    rh_lgfx_ready = true;
#else
    RG_LOGW("RetroHandheld wiring is unconfirmed; display initialization is disabled");
#endif
}

static void lcd_deinit(void)
{
    rh_lgfx_sync();
    rh_lgfx_deinit();
    rh_lgfx_ready = false;
}

static void lcd_sync(void)
{
    rh_lgfx_sync();
}

static void lcd_set_rotation(int rotation)
{
    (void)rotation; /* Landscape rotation is fixed during adapter initialization. */
}

static void lcd_set_backlight(float percent)
{
    (void)percent; /* Backlight remains module-powered; no GPIO is assigned. */
}

static void lcd_set_window(int left, int top, int width, int height)
{
    if (!rh_lgfx_ready) return;
    const esp_err_t result = rh_lgfx_set_window(left, top, width, height);
    if (result != ESP_OK)
        RG_LOGE("LovyanGFX address-window setup failed: %s", esp_err_to_name(result));
}

static inline uint16_t *lcd_get_buffer(size_t length)
{
    if (length > LCD_BUFFER_LENGTH) return NULL;
    return rh_lgfx_line_buffer;
}

static inline void lcd_send_buffer(uint16_t *buffer, size_t length)
{
    if (!rh_lgfx_ready || buffer != rh_lgfx_line_buffer || length == 0) return;
    const esp_err_t result = rh_lgfx_write_pixels(buffer, length);
    if (result != ESP_OK)
        RG_LOGE("LovyanGFX pixel transfer failed: %s", esp_err_to_name(result));
}
