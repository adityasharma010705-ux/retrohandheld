#include <stdio.h>
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"
#include "esp_log.h"
#include "rg_display.h" // Compile-check Retro-Go display API integration

static const char *TAG = "retrohandheld";

void app_main(void)
{
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);

    uint32_t flash_size = 0;
    esp_err_t flash_result = esp_flash_get_size(NULL, &flash_size);

    ESP_LOGI(TAG, "RetroHandheld ESP-IDF integration scaffold booted");
    ESP_LOGI(TAG, "Chip: %s, cores: %d, revision: %d",
             CONFIG_IDF_TARGET, chip_info.cores, chip_info.revision);
    if (flash_result == ESP_OK) {
        ESP_LOGI(TAG, "Detected flash size: %lu bytes", (unsigned long)flash_size);
    } else {
        ESP_LOGW(TAG, "Flash-size query failed: %s", esp_err_to_name(flash_result));
    }
    ESP_LOGI(TAG, "GPIOs intentionally remain unconfigured; display/input/audio are not initialized.");
}
