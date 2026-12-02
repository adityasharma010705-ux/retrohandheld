#include "ili9488_spi_espidf.h"

#include <limits.h>
#include <string.h>
#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static esp_err_t transmit(rh_ili9488_spi_adapter_t *adapter, const void *bytes, size_t length)
{
    if (!adapter || !adapter->device_initialized || !bytes || length == 0)
        return ESP_ERR_INVALID_ARG;

    spi_transaction_t transaction = {0};
    transaction.length = length * 8;
    transaction.tx_buffer = bytes;
    return spi_device_transmit(adapter->device, &transaction);
}

static bool pins_are_valid(const rh_ili9488_spi_config_t *config)
{
    if (config->mosi_gpio < 0 || config->sclk_gpio < 0 || config->cs_gpio < 0 ||
        config->dc_gpio < 0 || config->clock_hz <= 0 ||
        config->max_transfer_bytes < 2 || config->max_transfer_bytes > 16384 ||
        config->mosi_gpio >= GPIO_NUM_MAX || config->sclk_gpio >= GPIO_NUM_MAX ||
        config->cs_gpio >= GPIO_NUM_MAX || config->dc_gpio >= GPIO_NUM_MAX ||
        config->miso_gpio >= GPIO_NUM_MAX || config->reset_gpio >= GPIO_NUM_MAX ||
        config->miso_gpio < -1 || config->reset_gpio < -1)
        return false;
    if (config->mosi_gpio == config->sclk_gpio || config->mosi_gpio == config->cs_gpio ||
        config->mosi_gpio == config->dc_gpio || config->sclk_gpio == config->cs_gpio ||
        config->sclk_gpio == config->dc_gpio || config->cs_gpio == config->dc_gpio)
        return false;
    if (config->reset_gpio >= 0 && (config->reset_gpio == config->mosi_gpio ||
        config->reset_gpio == config->sclk_gpio || config->reset_gpio == config->cs_gpio ||
        config->reset_gpio == config->dc_gpio))
        return false;
    return true;
}

esp_err_t rh_ili9488_spi_adapter_init(rh_ili9488_spi_adapter_t *adapter,
                                      const rh_ili9488_spi_config_t *config)
{
    if (!adapter || !config || !pins_are_valid(config))
        return ESP_ERR_INVALID_ARG;

    memset(adapter, 0, sizeof(*adapter));
    adapter->config = *config;

    gpio_config_t dc_config = {
        .pin_bit_mask = 1ULL << config->dc_gpio,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    esp_err_t result = gpio_config(&dc_config);
    if (result != ESP_OK)
        goto fail;

    if (config->reset_gpio >= 0) {
        gpio_config_t reset_config = dc_config;
        reset_config.pin_bit_mask = 1ULL << config->reset_gpio;
        result = gpio_config(&reset_config);
        if (result != ESP_OK)
            goto fail;
        gpio_set_level(config->reset_gpio, 0);
        vTaskDelay(pdMS_TO_TICKS(10));
        gpio_set_level(config->reset_gpio, 1);
        vTaskDelay(pdMS_TO_TICKS(120));
    }

    spi_bus_config_t bus_config = {
        .mosi_io_num = config->mosi_gpio,
        .miso_io_num = config->miso_gpio,
        .sclk_io_num = config->sclk_gpio,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = (int)config->max_transfer_bytes
    };
    result = spi_bus_initialize(config->host, &bus_config, SPI_DMA_CH_AUTO);
    if (result != ESP_OK)
        goto fail;
    adapter->bus_initialized = true;

    spi_device_interface_config_t device_config = {
        .clock_speed_hz = config->clock_hz,
        .mode = 0,
        .spics_io_num = config->cs_gpio,
        .queue_size = 1
    };
    result = spi_bus_add_device(config->host, &device_config, &adapter->device);
    if (result != ESP_OK)
        goto fail;
    adapter->device_initialized = true;

    adapter->pixel_buffer_bytes = config->max_transfer_bytes;
    adapter->pixel_buffer = heap_caps_malloc(adapter->pixel_buffer_bytes, MALLOC_CAP_DMA);
    if (!adapter->pixel_buffer) {
        result = ESP_ERR_NO_MEM;
        goto fail;
    }
    return ESP_OK;

fail:
    rh_ili9488_spi_adapter_deinit(adapter);
    return result;
}

void rh_ili9488_spi_adapter_deinit(rh_ili9488_spi_adapter_t *adapter)
{
    if (!adapter)
        return;
    if (adapter->pixel_buffer) {
        heap_caps_free(adapter->pixel_buffer);
        adapter->pixel_buffer = NULL;
    }
    if (adapter->device_initialized) {
        spi_bus_remove_device(adapter->device);
        adapter->device_initialized = false;
    }
    if (adapter->bus_initialized) {
        spi_bus_free(adapter->config.host);
        adapter->bus_initialized = false;
    }
}

int rh_ili9488_spi_write_command(void *context, uint8_t command, const uint8_t *data, size_t length)
{
    rh_ili9488_spi_adapter_t *adapter = context;
    if (!adapter || !adapter->device_initialized || (length > 0 && !data))
        return ESP_ERR_INVALID_ARG;

    esp_err_t result = gpio_set_level(adapter->config.dc_gpio, 0);
    if (result != ESP_OK)
        return result;
    result = transmit(adapter, &command, sizeof(command));
    if (result != ESP_OK || length == 0)
        return result;

    result = gpio_set_level(adapter->config.dc_gpio, 1);
    if (result != ESP_OK)
        return result;
    return transmit(adapter, data, length);
}

int rh_ili9488_spi_delay_ms(void *context, uint32_t milliseconds)
{
    if (!context)
        return ESP_ERR_INVALID_ARG;
    vTaskDelay(pdMS_TO_TICKS(milliseconds));
    return ESP_OK;
}

int rh_ili9488_spi_write_pixels(void *context, const uint16_t *pixels, size_t count)
{
    rh_ili9488_spi_adapter_t *adapter = context;
    if (!adapter || !adapter->device_initialized || !pixels ||
        !adapter->pixel_buffer || adapter->pixel_buffer_bytes < 2)
        return ESP_ERR_INVALID_ARG;

    /* ILI9488 DBI Type-C SPI transfers RGB666: three bytes per pixel.
       The API accepts logical host-endian RGB565 and expands each channel to 6 bits. */
    const size_t max_pixels = adapter->pixel_buffer_bytes / 3;
    size_t offset = 0;
    while (offset < count) {
        const size_t chunk = (count - offset > max_pixels) ? max_pixels : (count - offset);
        uint8_t *out = adapter->pixel_buffer;
        for (size_t i = 0; i < chunk; ++i) {
            const uint16_t pixel = pixels[offset + i];
            const uint8_t red5 = (uint8_t)((pixel >> 11) & 0x1F);
            const uint8_t green6 = (uint8_t)((pixel >> 5) & 0x3F);
            const uint8_t blue5 = (uint8_t)(pixel & 0x1F);
            const uint8_t red6 = (uint8_t)((red5 << 1) | (red5 >> 4));
            const uint8_t blue6 = (uint8_t)((blue5 << 1) | (blue5 >> 4));
            out[i * 3] = (uint8_t)(red6 << 2);
            out[i * 3 + 1] = (uint8_t)(green6 << 2);
            out[i * 3 + 2] = (uint8_t)(blue6 << 2);
        }
        esp_err_t result = gpio_set_level(adapter->config.dc_gpio, 1);
        if (result != ESP_OK)
            return result;
        result = transmit(adapter, adapter->pixel_buffer, chunk * 2);
        if (result != ESP_OK)
            return result;
        offset += chunk;
    }
    return ESP_OK;
}

rh_ili9488_transport_t rh_ili9488_spi_transport(rh_ili9488_spi_adapter_t *adapter)
{
    rh_ili9488_transport_t transport = {
        .context = adapter,
        .write_command = rh_ili9488_spi_write_command,
        .delay_ms = rh_ili9488_spi_delay_ms,
        .write_pixels = rh_ili9488_spi_write_pixels
    };
    return transport;
}
