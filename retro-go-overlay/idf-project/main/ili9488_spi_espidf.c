#include "ili9488_spi_espidf.h"

#include <string.h>

#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static esp_err_t transmit(rh_ili9488_spi_adapter_t *adapter,
                          const void *bytes, size_t length)
{
    if (!adapter || !adapter->device_initialized || !bytes || length == 0)
        return ESP_ERR_INVALID_ARG;

    spi_transaction_t transaction = {0};
    transaction.length = length * 8;
    transaction.tx_buffer = bytes;
    return spi_device_transmit(adapter->device, &transaction);
}

/* Wait until a queued DMA transaction has stopped using its staging buffer. */
static esp_err_t wait_for_pixel_buffer(rh_ili9488_spi_adapter_t *adapter, unsigned index)
{
    if (!adapter || index > 1 || !adapter->pixel_transaction_pending[index])
        return ESP_OK;

    spi_transaction_t *completed = NULL;
    esp_err_t result = spi_device_get_trans_result(adapter->device, &completed, portMAX_DELAY);
    if (result != ESP_OK)
        return result;
    if (completed != &adapter->pixel_transactions[index])
        return ESP_FAIL;

    adapter->pixel_transaction_pending[index] = false;
    return ESP_OK;
}

static esp_err_t drain_pixel_transactions(rh_ili9488_spi_adapter_t *adapter)
{
    while (adapter->pixel_transaction_pending[0] ||
           adapter->pixel_transaction_pending[1]) {
        spi_transaction_t *completed = NULL;
        esp_err_t result = spi_device_get_trans_result(adapter->device, &completed, portMAX_DELAY);
        if (result != ESP_OK)
            return result;
        if (completed == &adapter->pixel_transactions[0])
            adapter->pixel_transaction_pending[0] = false;
        else if (completed == &adapter->pixel_transactions[1])
            adapter->pixel_transaction_pending[1] = false;
        else
            return ESP_FAIL;
    }
    return ESP_OK;
}

esp_err_t rh_ili9488_spi_sync(rh_ili9488_spi_adapter_t *adapter)
{
    if (!adapter || !adapter->device_initialized)
        return ESP_ERR_INVALID_STATE;
    return drain_pixel_transactions(adapter);
}

static bool pins_conflict(int first, int second)
{
    return first >= 0 && first == second;
}

static bool pins_are_valid(const rh_ili9488_spi_config_t *config)
{
    if (!config)
        return false;

    if ((config->host != SPI2_HOST && config->host != SPI3_HOST) ||
        config->mosi_gpio < 0 || config->sclk_gpio < 0 ||
        config->cs_gpio < 0 || config->dc_gpio < 0 ||
        config->clock_hz <= 0 ||
        config->max_transfer_bytes < 3 ||
        config->max_transfer_bytes > 16384 ||
        (config->bus_already_initialized && config->max_transfer_bytes > 4092) ||
        config->mosi_gpio >= GPIO_NUM_MAX ||
        config->sclk_gpio >= GPIO_NUM_MAX ||
        config->cs_gpio >= GPIO_NUM_MAX ||
        config->dc_gpio >= GPIO_NUM_MAX ||
        config->miso_gpio >= GPIO_NUM_MAX ||
        config->reset_gpio >= GPIO_NUM_MAX ||
        config->miso_gpio < -1 || config->reset_gpio < -1)
        return false;

    const int pins[] = {
        config->mosi_gpio, config->miso_gpio, config->sclk_gpio,
        config->cs_gpio, config->dc_gpio, config->reset_gpio
    };
    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i) {
        for (size_t j = i + 1; j < sizeof(pins) / sizeof(pins[0]); ++j) {
            if (pins_conflict(pins[i], pins[j]))
                return false;
        }
    }
    return true;
}

esp_err_t rh_ili9488_spi_adapter_init(rh_ili9488_spi_adapter_t *adapter,
                                      const rh_ili9488_spi_config_t *config)
{
    if (!adapter || !pins_are_valid(config))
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

        result = gpio_set_level(config->reset_gpio, 0);
        if (result != ESP_OK)
            goto fail;
        vTaskDelay(pdMS_TO_TICKS(10));
        result = gpio_set_level(config->reset_gpio, 1);
        if (result != ESP_OK)
            goto fail;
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
    if (!config->bus_already_initialized) {
        result = spi_bus_initialize(config->host, &bus_config, SPI_DMA_CH_AUTO);
        if (result != ESP_OK)
            goto fail;
        adapter->bus_initialized = true;
    }

    spi_device_interface_config_t device_config = {
        .clock_speed_hz = config->clock_hz,
        .mode = 0,
        .spics_io_num = config->cs_gpio,
        .queue_size = 2
    };
    result = spi_bus_add_device(config->host, &device_config, &adapter->device);
    if (result != ESP_OK)
        goto fail;
    adapter->device_initialized = true;

    adapter->pixel_buffer_bytes = config->max_transfer_bytes;
    adapter->pixel_buffer = heap_caps_malloc(adapter->pixel_buffer_bytes, MALLOC_CAP_DMA);
    adapter->pixel_buffer_alt = heap_caps_malloc(adapter->pixel_buffer_bytes, MALLOC_CAP_DMA);
    if (!adapter->pixel_buffer || !adapter->pixel_buffer_alt) {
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

    /* Pixel writes drain their queue before returning. This is a final guard
       for partial initialization or a future caller that exits unusually. */
    if (adapter->device_initialized && drain_pixel_transactions(adapter) != ESP_OK)
        return;

    if (adapter->pixel_buffer) {
        heap_caps_free(adapter->pixel_buffer);
        adapter->pixel_buffer = NULL;
    }
    if (adapter->pixel_buffer_alt) {
        heap_caps_free(adapter->pixel_buffer_alt);
        adapter->pixel_buffer_alt = NULL;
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

int rh_ili9488_spi_write_command(void *context, uint8_t command,
                                 const uint8_t *data, size_t length)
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
    if (!adapter || !adapter->device_initialized || !pixels || count == 0 ||
        !adapter->pixel_buffer || !adapter->pixel_buffer_alt ||
        adapter->pixel_buffer_bytes < 3)
        return ESP_ERR_INVALID_ARG;

    /* Queue one DMA transfer while converting the next chunk into the other
       DMA buffer. The two staging buffers remain owned by SPI until completion. */
    const size_t max_pixels = adapter->pixel_buffer_bytes / 3;
    size_t offset = 0;
    unsigned sequence = 0;
    esp_err_t result = gpio_set_level(adapter->config.dc_gpio, 1);
    if (result != ESP_OK)
        return result;

    while (offset < count) {
        const unsigned index = sequence & 1U;
        result = wait_for_pixel_buffer(adapter, index);
        if (result != ESP_OK) {
            (void)drain_pixel_transactions(adapter);
            return result;
        }

        const size_t remaining = count - offset;
        const size_t chunk = remaining > max_pixels ? max_pixels : remaining;
        uint8_t *out = index == 0 ? adapter->pixel_buffer : adapter->pixel_buffer_alt;
        rh_ili9488_rgb565_be_to_rgb666((const uint8_t *)pixels + offset * 2, out, chunk);

        spi_transaction_t *transaction = &adapter->pixel_transactions[index];
        memset(transaction, 0, sizeof(*transaction));
        transaction->length = chunk * 3 * 8;
        transaction->tx_buffer = out;
        result = spi_device_queue_trans(adapter->device, transaction, portMAX_DELAY);
        if (result != ESP_OK) {
            (void)drain_pixel_transactions(adapter);
            return result;
        }

        adapter->pixel_transaction_pending[index] = true;
        offset += chunk;
        ++sequence;
    }

    /* Leave queued DMA transfers running. The caller synchronizes at the
       frame boundary or before changing the panel address window. */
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
