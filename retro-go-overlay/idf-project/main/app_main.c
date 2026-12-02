#include <stdio.h>
#include "launcher.h"
#include "config.h"

#if defined(RETRO_GO)
#include "retrohandheld_input_adapter.h"
#include "ili9488_spi_espidf.h"
extern void rh_retrohandheld_boot(void);
/* Keep the dispatcher and every referenced emulator/launcher entry point in
 * the linked image while the physical-hardware runtime gate remains closed.
 * The volatile read below prevents link-time garbage collection from dropping
 * this otherwise-unreachable function graph. */
static void (* volatile s_retrohandheld_boot_entry)(void) = rh_retrohandheld_boot;
/* The Retro-Go component references these hooks from a separate static
 * archive. Direct anchors here make the adapter object available regardless
 * of static-library scan order, while all hardware functions remain no-ops. */
static void (* volatile s_input_init_entry)(void) = rh_retrohandheld_input_init;
static void (* volatile s_input_deinit_entry)(void) = rh_retrohandheld_input_deinit;
static uint32_t (* volatile s_input_read_entry)(void) = rh_retrohandheld_input_read;
/* Display hooks are defined in main-component archives but called from the
 * upstream Retro-Go display component. Anchor both implementation objects so
 * static-library ordering cannot hide their definitions at final link. */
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

void app_main(void)
{
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);

    uint32_t flash_size = 0;
    esp_err_t flash_result = esp_flash_get_size(NULL, &flash_size);

    rh_launcher_state_t launcher;
    rh_launcher_init(&launcher);

    ESP_LOGI(TAG, "RetroHandheld diagnostics + launcher state booted");
    ESP_LOGI(TAG, "Launcher default selection: %s",
             rh_launcher_menu_label(launcher.selected));
    ESP_LOGI(TAG, "Chip: %s, cores: %d, revision: %d",
             CONFIG_IDF_TARGET, chip_info.cores, chip_info.revision);
    if (flash_result == ESP_OK) {
        ESP_LOGI(TAG, "Detected flash size: %lu bytes", (unsigned long)flash_size);
    } else {
        ESP_LOGW(TAG, "Flash-size query failed: %s", esp_err_to_name(flash_result));
    }
    ESP_LOGI(TAG, "GPIOs remain unconfigured; display, input, SD and audio are not initialized.");
    log_memory_snapshot();

#if defined(RETRO_GO)
    /* This volatile pointer check deliberately retains the dispatcher and its
     * launcher/core call graph in the final ELF without starting hardware. */
    const int dispatcher_linked = (s_retrohandheld_boot_entry != NULL);
    const int input_adapter_linked = s_input_init_entry != NULL &&
                                     s_input_deinit_entry != NULL &&
                                     s_input_read_entry != NULL;
    ESP_LOGI(TAG, "Retro-Go dispatcher link check: %s",
             dispatcher_linked ? "present" : "missing");
    const int display_adapter_linked = s_display_adapter_init_entry != NULL &&
                                       s_display_init_entry != NULL;
    ESP_LOGI(TAG, "Retro-Go input adapter link check: %s",
             input_adapter_linked ? "present" : "missing");
    ESP_LOGI(TAG, "Retro-Go display adapter link check: %s",
             display_adapter_linked ? "present" : "missing");
#endif

#if defined(RETRO_GO) && RH_HARDWARE_WIRING_CONFIRMED
    ESP_LOGI(TAG, "Starting Retro-Go launcher/emulator dispatcher");
    s_retrohandheld_boot_entry();
    ESP_LOGE(TAG, "Retro-Go launcher returned unexpectedly");
#else
    ESP_LOGW(TAG, "Retro-Go runtime remains disabled until the board GPIO map is verified.");
#endif

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(10000));
        log_memory_snapshot();
    }
}
