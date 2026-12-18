#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_attr.h"
#include "esp_timer.h"
#include "ili9488_spi_espidf.h"

#ifndef RH_HARDWARE_WIRING_CONFIRMED
#define RH_HARDWARE_WIRING_CONFIRMED 0
#endif

/* rg_display.c defines LCD_BUFFER_LENGTH before including this driver. */
static DMA_ATTR uint16_t rh_ili9488_line_buffer[LCD_BUFFER_LENGTH];
static rh_ili9488_spi_adapter_t rh_ili9488_adapter;
static rh_ili9488_t rh_ili9488_display;
static bool rh_ili9488_ready;

/* Low-overhead transfer telemetry: separates DMA wait from submitted pixel
 * volume so the next optimization is based on the real bottleneck. */
static int64_t rh_display_stats_start_us;
static uint64_t rh_display_sync_wait_us;
static uint64_t rh_display_sync_calls;
static uint64_t rh_display_pixels_submitted;
static uint64_t rh_display_buffers_submitted;

static void lcd_init(void)
{
    rh_ili9488_ready = false;
    rh_display_stats_start_us = esp_timer_get_time();
    rh_display_sync_wait_us = 0;
    rh_display_sync_calls = 0;
    rh_display_pixels_submitted = 0;
    rh_display_buffers_submitted = 0;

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
        .max_transfer_bytes = RH_DISPLAY_MAX_TRANSFER_BYTES,
        .bus_already_initialized = false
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
    return;
#else
    RG_LOGW("RetroHandheld wiring is unconfirmed; ILI9488 hardware initialization is disabled");
    return; /* Keep the diagnostic target bootable without touching GPIOs. */
#endif
}

static void lcd_deinit(void)
{
    if (rh_ili9488_ready || rh_ili9488_adapter.bus_initialized ||
        rh_ili9488_adapter.device_initialized || rh_ili9488_adapter.pixel_buffer) {
        rh_ili9488_spi_adapter_deinit(&rh_ili9488_adapter);
    }
    rh_ili9488_ready = false;
    return;
}

static void lcd_sync(void)
{
    if (!rh_ili9488_ready)
        return;
    const int64_t sync_start_us = esp_timer_get_time();
    const esp_err_t result = rh_ili9488_spi_sync(&rh_ili9488_adapter);
    const int64_t sync_end_us = esp_timer_get_time();
    if (result != ESP_OK) {
        RG_LOGE("ILI9488 DMA synchronization failed: %s", esp_err_to_name(result));
        return;
    }

    rh_display_sync_wait_us += (uint64_t)(sync_end_us - sync_start_us);
    ++rh_display_sync_calls;

    /* Report once every five seconds, not once per frame. This does not alter
     * SPI timing or synchronization; it exposes the DMA wait share and load. */
    if (sync_end_us - rh_display_stats_start_us >= 5000000) {
        const uint64_t elapsed_us = (uint64_t)(sync_end_us - rh_display_stats_start_us);
        const uint64_t wait_permille = elapsed_us
            ? (rh_display_sync_wait_us * 1000U) / elapsed_us : 0;
        RG_LOGI("ILI9488 perf/5s: pixels=%llu buffers=%llu syncs=%llu dma_wait=%llums (%llu.%u%%)",
                (unsigned long long)rh_display_pixels_submitted,
                (unsigned long long)rh_display_buffers_submitted,
                (unsigned long long)rh_display_sync_calls,
                (unsigned long long)(rh_display_sync_wait_us / 1000U),
                (unsigned long long)(wait_permille / 10U),
                (unsigned)(wait_permille % 10U));
        rh_display_stats_start_us = sync_end_us;
        rh_display_sync_wait_us = 0;
        rh_display_sync_calls = 0;
        rh_display_pixels_submitted = 0;
        rh_display_buffers_submitted = 0;
    }
}

static void lcd_set_rotation(int rotation)
{
    /* Rotation is applied by the panel MADCTL configuration at init. */
    (void)rotation;
}

static void lcd_set_backlight(float percent)
{
    /* Backlight polarity/drive circuit is unknown; do not energize it yet. */
    (void)percent;
    return;
}

static void lcd_set_window(int left, int top, int width, int height)
{
    if (!rh_ili9488_ready || left < 0 || top < 0 || width <= 0 || height <= 0 ||
        left >= RG_SCREEN_WIDTH || top >= RG_SCREEN_HEIGHT ||
        width > RG_SCREEN_WIDTH - left || height > RG_SCREEN_HEIGHT - top)
        return;

    /* Finish the previous frame before issuing new panel commands. Pixel
       data itself is queued asynchronously between these window boundaries. */
    lcd_sync();
    rh_ili9488_set_window(&rh_ili9488_display,
                          (uint16_t)left, (uint16_t)top,
                          (uint16_t)width, (uint16_t)height);
}

static inline uint16_t *lcd_get_buffer(size_t length)
{
    if (length > LCD_BUFFER_LENGTH)
        return NULL;
    return rh_ili9488_line_buffer;
}

static inline void lcd_send_buffer(uint16_t *buffer, size_t length)
{
    if (buffer != rh_ili9488_line_buffer)
        return;
    if (length == 0)
        return;
    if (!rh_ili9488_ready)
        return;

    const int result = rh_ili9488_write_pixels(&rh_ili9488_display, buffer, length);
    if (result != RH_ILI9488_OK) {
        RG_LOGE("ILI9488 pixel transfer failed: %d", result);
        return;
    }
    rh_display_pixels_submitted += length;
    ++rh_display_buffers_submitted;
    return;
}

