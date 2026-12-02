#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_attr.h"
#include "ili9488_spi_espidf.h"

#ifndef RH_HARDWARE_WIRING_CONFIRMED
#define RH_HARDWARE_WIRING_CONFIRMED 0
#endif

/* Retro-Go uses one synchronous line buffer at a time in this driver path. */
static DMA_ATTR uint16_t rh_ili9488_line_buffer[LCD_BUFFER_LENGTH];
static rh_ili9488_spi_adapter_t rh_ili9488_adapter;
static rh_ili9488_t rh_ili9488_display;
static bool rh_ili9488_ready;

static void lcd_init(void)
{
    rh_ili9488_ready = false;

#if RH_HARDWARE_WIRING_CONFIRMED
    const rh_ili9488_spi_config_t config = {
        .host = RG_SCREEN_HOST,
        .mosi_gpio = RG_GPIO_LCD_MOSI,
        .miso_gpio = RG_GPIO_LCD_MISO,
        .sclk_gpio = RG_GPIO_LCD_CLK,
        .cs_gpio = RG_GPIO_LCD_CS,
        .dc_gpio = RG_GPIO_LCD_DC,
        .reset_gpio = RG_GPIO_LCD_RST,
        .clock_hz = RG_SCREEN_SPEED,
        .max_transfer_bytes = 16384
    };

    esp_err_t result = rh_ili9488_spi_adapter_init(&rh_ili9488_adapter, &config);
    if (result != ESP_OK) {
        RG_LOGE("ILI9488 SPI adapter initialization failed: %s", esp_err_to_name(result));
        return;
    }

    const rh_ili9488_transport_t transport = rh_ili9488_spi_transport(&rh_ili9488_adapter);
    if (rh_ili9488_init(&rh_ili9488_display, &transport,
                        RG_SCREEN_WIDTH, RG_SCREEN_HEIGHT, RG_SCREEN_MADCTL) != RH_ILI9488_OK) {
        RG_LOGE("ILI9488 panel initialization sequence failed");
        rh_ili9488_spi_adapter_deinit(&rh_ili9488_adapter);
        return;
    }

    rh_ili9488_ready = true;
#else
    RG_LOGW("RetroHandheld hardware wiring is unconfirmed; ILI9488 initialization is disabled");
#endif
}

static void lcd_deinit(void)
{
    if (rh_ili9488_ready || rh_ili9488_adapter.bus_initialized ||
        rh_ili9488_adapter.device_initialized || rh_ili9488_adapter.pixel_buffer) {
        rh_ili9488_spi_adapter_deinit(&rh_ili9488_adapter);
    }
    rh_ili9488_ready = false;
}

static void lcd_set_backlight(float percent)
{
    /* Backlight polarity and drive circuit are unknown; keep disabled. */
    (void)percent;
}

static void lcd_set_rotation(int rotation)
{
    /* MADCTL/rotation remains a compile-time placeholder until panel testing. */
    (void)rotation;
}

static inline uint16_t *lcd_get_buffer(size_t length)
{
    if (length > LCD_BUFFER_LENGTH)
        return NULL;
    return rh_ili9488_line_buffer;
}

static inline void lcd_send_buffer(uint16_t *buffer, size_t length)
{
    if (buffer != rh_ili9488_line_buffer || length == 0 || !rh_ili9488_ready)
        return;

    const int result = rh_ili9488_write_pixels(&rh_ili9488_display, buffer, length);
    if (result != RH_ILI9488_OK)
        RG_LOGE("ILI9488 pixel transfer failed: %d", result);
}

static void lcd_set_window(int left, int top, int width, int height)
{
    if (!rh_ili9488_ready || left < 0 || top < 0 || width <= 0 || height <= 0)
        return;

    const int result = rh_ili9488_set_window(&rh_ili9488_display,
                                             (uint16_t)left, (uint16_t)top,
                                             (uint16_t)width, (uint16_t)height);
    if (result != RH_ILI9488_OK)
        RG_LOGE("ILI9488 address-window setup failed: %d", result);
}

static void lcd_sync(void)
{
    /* spi_device_transmit() is blocking, so all pixels are complete on return. */
}

const rg_display_driver_t rg_display_driver_retrohandheld_ili9488 = {
    .name = "retrohandheld-ili9488",
};
