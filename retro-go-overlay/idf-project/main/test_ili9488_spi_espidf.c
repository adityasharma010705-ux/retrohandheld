#include "ili9488_spi_espidf.h"
#include "esp_heap_caps.h"
#include "driver/gpio.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int bus_init_calls, bus_free_calls, add_calls, remove_calls;
static int gpio_config_calls, gpio_level_calls, delay_calls, tx_calls;
static int fail_add;
static spi_bus_config_t captured_bus;
static spi_device_interface_config_t captured_device;
static uint8_t captured_tx[5000];
static size_t captured_tx_bytes;
static size_t tx_lengths[16];
static int dc_levels[8];
static size_t dc_count;
static spi_transaction_t *queued[16];
static size_t queue_head, queue_tail;
static int fake_device;

esp_err_t spi_bus_initialize(spi_host_device_t host, const spi_bus_config_t *cfg, int dma)
{
    assert(host == SPI2_HOST && dma == SPI_DMA_CH_AUTO);
    captured_bus = *cfg;
    ++bus_init_calls;
    return ESP_OK;
}
esp_err_t spi_bus_free(spi_host_device_t host)
{
    assert(host == SPI2_HOST);
    ++bus_free_calls;
    return ESP_OK;
}
esp_err_t spi_bus_add_device(spi_host_device_t host, const spi_device_interface_config_t *cfg,
                             spi_device_handle_t *device)
{
    assert(host == SPI2_HOST);
    captured_device = *cfg;
    ++add_calls;
    if (fail_add) return ESP_ERR_INVALID_STATE;
    *device = &fake_device;
    return ESP_OK;
}
esp_err_t spi_bus_remove_device(spi_device_handle_t device)
{
    assert(device == &fake_device);
    ++remove_calls;
    return ESP_OK;
}
static void capture_transaction(spi_transaction_t *transaction)
{
    assert(transaction && transaction->tx_buffer && transaction->length % 8 == 0);
    const size_t bytes = transaction->length / 8;
    assert(bytes <= sizeof(captured_tx));
    memcpy(captured_tx, transaction->tx_buffer, bytes);
    captured_tx_bytes = bytes;
    if (tx_calls < 16) tx_lengths[tx_calls] = bytes;
    ++tx_calls;
}
esp_err_t spi_device_transmit(spi_device_handle_t device, spi_transaction_t *transaction)
{
    assert(device == &fake_device);
    capture_transaction(transaction);
    return ESP_OK;
}
esp_err_t spi_device_queue_trans(spi_device_handle_t device, spi_transaction_t *transaction,
                                 uint32_t ticks)
{
    assert(device == &fake_device && ticks == UINT32_MAX);
    assert(queue_tail < 16);
    capture_transaction(transaction);
    queued[queue_tail++] = transaction;
    return ESP_OK;
}
esp_err_t spi_device_get_trans_result(spi_device_handle_t device, spi_transaction_t **transaction,
                                      uint32_t ticks)
{
    assert(device == &fake_device && ticks == UINT32_MAX);
    assert(transaction && queue_head < queue_tail);
    *transaction = queued[queue_head++];
    return ESP_OK;
}
esp_err_t gpio_config(const gpio_config_t *cfg)
{
    assert(cfg && cfg->pin_bit_mask != 0 && cfg->mode == GPIO_MODE_OUTPUT);
    ++gpio_config_calls;
    return ESP_OK;
}
esp_err_t gpio_set_level(gpio_num_t gpio, uint32_t level)
{
    assert(gpio >= 0 && level <= 1);
    if (dc_count < 8) dc_levels[dc_count++] = (int)level;
    ++gpio_level_calls;
    return ESP_OK;
}
void *heap_caps_malloc(size_t size, unsigned caps)
{
    assert(caps == MALLOC_CAP_DMA);
    return malloc(size);
}
void heap_caps_free(void *ptr) { free(ptr); }
void vTaskDelay(uint32_t ticks) { (void)ticks; ++delay_calls; }

static rh_ili9488_spi_config_t valid_config(void)
{
    rh_ili9488_spi_config_t cfg = {
        .host = SPI2_HOST, .mosi_gpio = 11, .miso_gpio = -1,
        .sclk_gpio = 12, .cs_gpio = 10, .dc_gpio = 9,
        .reset_gpio = -1, .clock_hz = 20000000,
        .max_transfer_bytes = 4092, .bus_already_initialized = false
    };
    return cfg;
}

static void test_validation_and_lifecycle(void)
{
    rh_ili9488_spi_adapter_t adapter;
    rh_ili9488_spi_config_t cfg = valid_config();
    assert(rh_ili9488_spi_adapter_init(NULL, &cfg) == ESP_ERR_INVALID_ARG);
    cfg.mosi_gpio = -1;
    assert(rh_ili9488_spi_adapter_init(&adapter, &cfg) == ESP_ERR_INVALID_ARG);
    cfg = valid_config();
    cfg.dc_gpio = cfg.cs_gpio;
    assert(rh_ili9488_spi_adapter_init(&adapter, &cfg) == ESP_ERR_INVALID_ARG);
    cfg = valid_config();
    cfg.max_transfer_bytes = 2;
    assert(rh_ili9488_spi_adapter_init(&adapter, &cfg) == ESP_ERR_INVALID_ARG);
    cfg = valid_config();
    cfg.bus_already_initialized = true;
    cfg.max_transfer_bytes = 4093;
    assert(rh_ili9488_spi_adapter_init(&adapter, &cfg) == ESP_ERR_INVALID_ARG);

    cfg = valid_config();
    assert(rh_ili9488_spi_adapter_init(&adapter, &cfg) == ESP_OK);
    assert(adapter.bus_initialized && adapter.device_initialized);
    assert(adapter.pixel_buffer && adapter.pixel_buffer_alt);
    assert(adapter.pixel_buffer_bytes == 4092);
    assert(captured_bus.mosi_io_num == 11 && captured_bus.miso_io_num == -1);
    assert(captured_bus.sclk_io_num == 12 && captured_bus.max_transfer_sz == 4092);
    assert(captured_device.clock_speed_hz == 20000000 && captured_device.spics_io_num == 10);
    assert(captured_device.queue_size == 2);
    assert(gpio_config_calls == 1);

    rh_ili9488_spi_adapter_deinit(&adapter);
    assert(!adapter.bus_initialized && !adapter.device_initialized &&
           !adapter.pixel_buffer && !adapter.pixel_buffer_alt);
    assert(remove_calls == 1 && bus_free_calls == 1);
}

static void test_command_and_rgb666_chunking(void)
{
    rh_ili9488_spi_adapter_t adapter;
    rh_ili9488_spi_config_t cfg = valid_config();
    assert(rh_ili9488_spi_adapter_init(&adapter, &cfg) == ESP_OK);

    const uint8_t payload[] = {0x12, 0x34};
    assert(rh_ili9488_spi_write_command(&adapter, 0x2A, payload, sizeof(payload)) == ESP_OK);
    assert(tx_calls == 2 && tx_lengths[0] == 1 && tx_lengths[1] == 2);
    assert(captured_tx_bytes == 2 && captured_tx[0] == 0x12 && captured_tx[1] == 0x34);
    assert(dc_levels[0] == 0 && dc_levels[1] == 1);

    enum { PIXELS = 1365 };
    uint16_t *pixels = calloc(PIXELS, sizeof(*pixels));
    assert(pixels);
    for (size_t i = 0; i < PIXELS; ++i) pixels[i] = 0x00F8; /* little-endian bytes F8 00 => red */
    assert(rh_ili9488_spi_write_pixels(&adapter, pixels, PIXELS) == ESP_OK);
    assert(tx_calls == 4);
    assert(tx_lengths[2] == 4092 && tx_lengths[3] == 3);
    assert(queue_head == 0 && queue_tail == 2); /* asynchronous until sync */
    assert(rh_ili9488_spi_sync(&adapter) == ESP_OK);
    assert(queue_head == queue_tail);
    assert(captured_tx_bytes == 3);
    assert(captured_tx[0] == 0xFC && captured_tx[1] == 0x00 && captured_tx[2] == 0x00);
    free(pixels);
    rh_ili9488_spi_adapter_deinit(&adapter);
}

static void test_three_chunk_queue_completion_order(void)
{
    rh_ili9488_spi_adapter_t adapter;
    rh_ili9488_spi_config_t cfg = valid_config();
    assert(rh_ili9488_spi_adapter_init(&adapter, &cfg) == ESP_OK);

    enum { PIXELS = 3000 };
    uint16_t *pixels = calloc(PIXELS, sizeof(*pixels));
    assert(pixels);
    const int before = tx_calls;
    const size_t queue_before = queue_head;
    assert(rh_ili9488_spi_write_pixels(&adapter, pixels, PIXELS) == ESP_OK);
    assert(tx_calls - before == 3);
    assert(tx_lengths[before] == 4092);
    assert(tx_lengths[before + 1] == 4092);
    assert(tx_lengths[before + 2] == (3000 - 2728) * 3);
    assert(queue_head == queue_before + 1 && queue_tail == queue_before + 3); /* first buffer recycled; two remain queued */
    assert(adapter.pixel_transaction_pending[0] && adapter.pixel_transaction_pending[1]);
    assert(rh_ili9488_spi_sync(&adapter) == ESP_OK);
    assert(queue_head == queue_tail);
    assert(!adapter.pixel_transaction_pending[0] && !adapter.pixel_transaction_pending[1]);
    free(pixels);
    rh_ili9488_spi_adapter_deinit(&adapter);
}

static void test_preinitialized_bus_ownership(void)
{
    rh_ili9488_spi_adapter_t adapter;
    rh_ili9488_spi_config_t cfg = valid_config();
    cfg.bus_already_initialized = true;
    const int init_before = bus_init_calls;
    const int free_before = bus_free_calls;
    assert(rh_ili9488_spi_adapter_init(&adapter, &cfg) == ESP_OK);
    assert(!adapter.bus_initialized && bus_init_calls == init_before);
    rh_ili9488_spi_adapter_deinit(&adapter);
    assert(bus_free_calls == free_before);
}

int main(void)
{
    test_validation_and_lifecycle();
    test_command_and_rgb666_chunking();
    test_three_chunk_queue_completion_order();
    test_preinitialized_bus_ownership();
    puts("ILI9488 ESP-IDF SPI adapter host tests passed");
    return 0;
}
