#include <stdio.h>
#include <string.h>
#include "launcher.h"
#include "config.h"

#if defined(RETRO_GO)
#include "retrohandheld_input_adapter.h"
#include "ili9488_spi_espidf.h"
#include "xpt2046_spi_espidf.h"
#include "usb_gamepad_tinyusb.h"
extern void rh_retrohandheld_boot(void);
/* Retain the dispatcher and adapters in the linked firmware image. */
static void (* volatile s_retrohandheld_boot_entry)(void) = rh_retrohandheld_boot;
static void (* volatile s_input_init_entry)(void) = rh_retrohandheld_input_init;
static esp_err_t (* volatile s_usb_gamepad_start_entry)(void) = rh_usb_gamepad_tinyusb_start;
static void (* volatile s_input_deinit_entry)(void) = rh_retrohandheld_input_deinit;
static uint32_t (* volatile s_input_read_entry)(void) = rh_retrohandheld_input_read;
static esp_err_t (* volatile s_display_adapter_init_entry)(
    rh_ili9488_spi_adapter_t *, const rh_ili9488_spi_config_t *) = rh_ili9488_spi_adapter_init;
static int (* volatile s_display_init_entry)(
    rh_ili9488_t *, const rh_ili9488_transport_t *, uint16_t, uint16_t, uint8_t) = rh_ili9488_init;
#endif


#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "retrohandheld";

#if defined(RETRO_GO)
/* Production display objects live for the lifetime of the console. */
static rh_ili9488_spi_adapter_t s_display_adapter;
static rh_ili9488_t s_display;

/* Fail closed until every required display signal has a verified GPIO. */
static esp_err_t rh_display_start(void)
{
    if (RG_GPIO_LCD_MOSI < 0 || RG_GPIO_LCD_CLK < 0 ||
        RG_GPIO_LCD_CS < 0 || RG_GPIO_LCD_DC < 0 ||
        RG_SCREEN_WIDTH == 0 || RG_SCREEN_HEIGHT == 0) {
        ESP_LOGW(TAG, "ILI9488 runtime not started: display GPIO map is unset");
        return ESP_ERR_INVALID_STATE;
    }

    rh_ili9488_spi_config_t config = {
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

    esp_err_t result = rh_ili9488_spi_adapter_init(&s_display_adapter, &config);
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "ILI9488 adapter startup failed: %s", esp_err_to_name(result));
        return result;
    }

    rh_ili9488_transport_t transport =
        rh_ili9488_spi_transport(&s_display_adapter);
    if (rh_ili9488_init(&s_display, &transport, RG_SCREEN_WIDTH,
                        RG_SCREEN_HEIGHT, RG_SCREEN_MADCTL) != RH_ILI9488_OK) {
        ESP_LOGE(TAG, "ILI9488 controller startup failed");
        rh_ili9488_spi_adapter_deinit(&s_display_adapter);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "ILI9488 production display driver initialized");
    return ESP_OK;
}
#endif

static void log_memory_snapshot(void)
{
    const size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    const size_t internal_total = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    const size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    const size_t psram_total = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    const size_t heap_free = esp_get_free_heap_size();
    const size_t heap_min = esp_get_minimum_free_heap_size();

    ESP_LOGI(TAG, "Heap: free=%u min-free=%u bytes",
             (unsigned)heap_free, (unsigned)heap_min);
    ESP_LOGI(TAG, "Internal RAM: free=%u / total=%u bytes",
             (unsigned)internal_free, (unsigned)internal_total);
    if (psram_total > 0) {
        ESP_LOGI(TAG, "PSRAM: free=%u / total=%u bytes",
                 (unsigned)psram_free, (unsigned)psram_total);
    } else {
        ESP_LOGW(TAG, "PSRAM is not available to the allocator");
    }
}

#if defined(RETRO_GO) && RH_TOUCH_ONLY_TEST
static esp_err_t run_touch_only_test(void)
{
    /* Initialize SPI2 without touching LCD CS/DC/RESET or requiring LCD power. */
    spi_bus_config_t bus = {
        .mosi_io_num = RG_GPIO_LCD_MOSI,
        .miso_io_num = RG_GPIO_LCD_MISO,
        .sclk_io_num = RG_GPIO_LCD_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 64
    };
    esp_err_t result = spi_bus_initialize(RG_SCREEN_HOST, &bus, SPI_DMA_CH_AUTO);
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Touch SPI bus init failed: %s", esp_err_to_name(result));
        return result;
    }
    rh_xpt2046_espidf_t touch_adapter;
    result = rh_xpt2046_espidf_attach(&touch_adapter, RG_SCREEN_HOST,
                                      RG_GPIO_TOUCH_CS, RG_TOUCH_CLOCK_HZ);
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "XPT2046 attach failed: %s", esp_err_to_name(result));
        spi_bus_free(RG_SCREEN_HOST);
        return result;
    }
    rh_xpt2046_transport_t transport = rh_xpt2046_espidf_transport(&touch_adapter);
    ESP_LOGI(TAG, "TOUCH-ONLY TEST READY. Serial monitor: 115200 baud. Tap and move finger.");
    bool was_touched = false;
    uint16_t last_x = 0, last_y = 0;
    while (true) {
        rh_xpt2046_sample_t sample;
        if (rh_xpt2046_read_filtered(&transport, &sample, 3) == RH_XPT2046_OK) {
            if (sample.touched) {
                if (!was_touched || sample.raw_x != last_x || sample.raw_y != last_y) {
                    ESP_LOGI(TAG, "TOUCH DOWN/MOVE raw_x=%u raw_y=%u z1=%u z2=%u",
                             sample.raw_x, sample.raw_y, sample.z1, sample.z2);
                }
                last_x = sample.raw_x;
                last_y = sample.raw_y;
            } else if (was_touched) {
                ESP_LOGI(TAG, "TOUCH UP");
            }
            was_touched = sample.touched;
        } else {
            ESP_LOGW(TAG, "XPT2046 read failed");
        }
        vTaskDelay(pdMS_TO_TICKS(80));
    }
}
#endif

#if defined(RETRO_GO) && RH_DISPLAY_TEST_ONLY
static esp_err_t run_display_colour_test(void)
{
    rh_ili9488_spi_adapter_t adapter;
    rh_ili9488_spi_config_t config = {
        .host = RG_SCREEN_HOST,
        .mosi_gpio = RG_GPIO_LCD_MOSI,
        .miso_gpio = RG_GPIO_LCD_MISO,
        .sclk_gpio = RG_GPIO_LCD_CLK,
        .cs_gpio = RG_GPIO_LCD_CS,
        .dc_gpio = RG_GPIO_LCD_DC,
        .reset_gpio = RG_GPIO_LCD_RST,
        .clock_hz = RH_DISPLAY_TEST_CLOCK_HZ,
        .max_transfer_bytes = RH_DISPLAY_MAX_TRANSFER_BYTES,
        .bus_already_initialized = false
    };

    esp_err_t result = rh_ili9488_spi_adapter_init(&adapter, &config);
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "ILI9488 SPI adapter init failed: %s", esp_err_to_name(result));
        return result;
    }

    rh_ili9488_transport_t transport = rh_ili9488_spi_transport(&adapter);
    rh_ili9488_t display;
    if (rh_ili9488_init(&display, &transport, RG_SCREEN_WIDTH,
                        RG_SCREEN_HEIGHT, RG_SCREEN_MADCTL) != RH_ILI9488_OK) {
        ESP_LOGE(TAG, "ILI9488 controller initialization failed");
        rh_ili9488_spi_adapter_deinit(&adapter);
        return ESP_FAIL;
    }

    /* The adapter accepts big-endian RGB565 byte order from the Retro-Go path. */
    uint16_t row[RG_SCREEN_WIDTH];
    static const uint16_t colours[] = {
        0xF800, /* red */
        0x07E0, /* green */
        0x001F, /* blue */
        0xFFFF, /* white */
        0x0000  /* black */
    };
    const uint16_t band_height = RG_SCREEN_HEIGHT / 5;

    for (size_t band = 0; band < sizeof(colours) / sizeof(colours[0]); ++band) {
        const uint16_t wire_pixel = (uint16_t)((colours[band] << 8) |
                                               (colours[band] >> 8));
        for (size_t x = 0; x < RG_SCREEN_WIDTH; ++x)
            row[x] = wire_pixel;

        const uint16_t y = (uint16_t)(band * band_height);
        const uint16_t height = (band == 4)
            ? (uint16_t)(RG_SCREEN_HEIGHT - y) : band_height;
        if (rh_ili9488_set_window(&display, 0, y, RG_SCREEN_WIDTH, height) != RH_ILI9488_OK) {
            ESP_LOGE(TAG, "ILI9488 set-window failed in colour band %u", (unsigned)band);
            rh_ili9488_spi_adapter_deinit(&adapter);
            return ESP_FAIL;
        }
        for (uint16_t line = 0; line < height; ++line) {
            if (rh_ili9488_write_pixels(&display, row, RG_SCREEN_WIDTH) != RH_ILI9488_OK) {
                ESP_LOGE(TAG, "ILI9488 pixel transfer failed in colour band %u", (unsigned)band);
                rh_ili9488_spi_adapter_deinit(&adapter);
                return ESP_FAIL;
            }
        }
    }

    ESP_LOGI(TAG, "ILI9488 display test completed: red/green/blue/white/black bands");

#if RH_TOUCH_TEST_ONLY
    /* The ILI9488 adapter initialized SPI2; attach XPT2046 as a second device
       on that same bus. GPIO13 is shared MISO and GPIO7 is touch chip-select. */
    rh_xpt2046_espidf_t touch_adapter;
    result = rh_xpt2046_espidf_attach(&touch_adapter, RG_SCREEN_HOST,
                                      RG_GPIO_TOUCH_CS, RG_TOUCH_CLOCK_HZ);
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "XPT2046 attach failed: %s", esp_err_to_name(result));
        rh_ili9488_spi_adapter_deinit(&adapter);
        return result;
    }

    rh_xpt2046_transport_t touch_transport =
        rh_xpt2046_espidf_transport(&touch_adapter);
    ESP_LOGI(TAG, "Stage 2 touch test active: tap the panel; raw X/Y and pressure will be logged");
    bool previous_touch = false;
    uint16_t previous_x = 0, previous_y = 0;
    while (true) {
        rh_xpt2046_sample_t sample;
        if (rh_xpt2046_read_filtered(&touch_transport, &sample, 3) == RH_XPT2046_OK) {
            if (sample.touched) {
                if (!previous_touch || sample.raw_x != previous_x || sample.raw_y != previous_y) {
                    ESP_LOGI(TAG, "Touch DOWN raw_x=%u raw_y=%u z1=%u z2=%u",
                             sample.raw_x, sample.raw_y, sample.z1, sample.z2);
                }
                previous_x = sample.raw_x;
                previous_y = sample.raw_y;
            } else if (previous_touch) {
                ESP_LOGI(TAG, "Touch UP");
            }
            previous_touch = sample.touched;
        } else {
            ESP_LOGW(TAG, "XPT2046 read failed");
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
#endif

    /* Keep the display SPI bus alive for the touch controller. */
    return ESP_OK;
}
#endif

void app_main(void)
{
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);

    uint32_t flash_size = 0;
    esp_err_t flash_result = esp_flash_get_size(NULL, &flash_size);

    rh_launcher_state_t launcher;
    rh_launcher_init(&launcher);

    ESP_LOGI(TAG, "RetroHandheld boot diagnostics");
    ESP_LOGI(TAG, "Launcher default selection: %s",
             rh_launcher_menu_label(launcher.selected));
    ESP_LOGI(TAG, "Chip: %s, cores: %d, revision: %d",
             CONFIG_IDF_TARGET, chip_info.cores, chip_info.revision);
    if (flash_result == ESP_OK)
        ESP_LOGI(TAG, "Detected flash size: %lu bytes", (unsigned long)flash_size);
    else
        ESP_LOGW(TAG, "Flash-size query failed: %s", esp_err_to_name(flash_result));
    log_memory_snapshot();

#if defined(RETRO_GO)
    ESP_LOGI(TAG, "Retro-Go dispatcher link check: %s",
             s_retrohandheld_boot_entry ? "present" : "missing");
    ESP_LOGI(TAG, "Input adapter link check: %s",
             (s_input_init_entry && s_input_deinit_entry && s_input_read_entry)
                 ? "present" : "missing");
    ESP_LOGI(TAG, "USB gamepad transport link check: %s",
             s_usb_gamepad_start_entry ? "present" : "missing");
    ESP_LOGI(TAG, "Display adapter link check: %s",
             (s_display_adapter_init_entry && s_display_init_entry)
                 ? "present" : "missing");
#endif

#if defined(RETRO_GO) && RH_TOUCH_ONLY_TEST
    ESP_LOGI(TAG, "Touch-only diagnostic: LCD signals are not initialized");
    if (run_touch_only_test() != ESP_OK)
        ESP_LOGE(TAG, "Touch-only test failed; check XPT2046 power and SPI wiring");
#elif defined(RETRO_GO) && RH_DISPLAY_TEST_ONLY
    ESP_LOGI(TAG, "Stage 2: initializing ILI9488 and XPT2046 touch; SD, controls and audio stay disabled");
    if (run_display_colour_test() != ESP_OK)
        ESP_LOGE(TAG, "Display test failed; check panel power, backlight and SPI wiring");
#elif defined(RETRO_GO) && RH_HARDWARE_WIRING_CONFIRMED
    const esp_err_t display_result = rh_display_start();
    if (display_result != ESP_OK)
        ESP_LOGW(TAG, "Display unavailable; refusing unsafe peripheral fallback");

    ESP_LOGI(TAG, "Starting native USB HID gamepad transport");
    const esp_err_t usb_result = s_usb_gamepad_start_entry();
    if (usb_result != ESP_OK)
        ESP_LOGW(TAG, "USB gamepad unavailable: %s; continuing console boot",
                 esp_err_to_name(usb_result));
    ESP_LOGI(TAG, "Starting Retro-Go launcher/emulator dispatcher");
    s_retrohandheld_boot_entry();
    ESP_LOGE(TAG, "Retro-Go launcher returned unexpectedly");
#else
    ESP_LOGW(TAG, "Hardware runtime is disabled; no unverified peripheral will be initialized");
#endif

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(10000));
        log_memory_snapshot();
    }
}
