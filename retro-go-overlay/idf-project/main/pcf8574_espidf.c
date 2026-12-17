#include "pcf8574_espidf.h"
#include <stdbool.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "esp_log.h"

static const char *TAG = "rh_pcf8574";

/* Share one ESP-IDF 5.x I2C master bus between both PCF8574 expanders. */
static i2c_master_bus_handle_t s_bus;
static i2c_port_t s_bus_port;
static gpio_num_t s_bus_sda = GPIO_NUM_NC;
static gpio_num_t s_bus_scl = GPIO_NUM_NC;

int rh_pcf8574_init(rh_pcf8574_t *dev, i2c_port_t port,
                    gpio_num_t sda, gpio_num_t scl, uint8_t address,
                    uint32_t clock_hz)
{
    if (!dev || sda < 0 || scl < 0 || sda == scl ||
        address < 0x20 || address > 0x27 || clock_hz == 0)
        return -1;

    /* Reject a conflicting bus request before clearing a caller's live handle. */
    if (s_bus && (s_bus_port != port || s_bus_sda != sda || s_bus_scl != scl)) {
        ESP_LOGE(TAG, "I2C bus already claimed with different config (port=%d SDA=%d SCL=%d)",
                 (int)s_bus_port, (int)s_bus_sda, (int)s_bus_scl);
        return -1;
    }

    /* A fresh or compatible initialization starts with a clean device record. */
    memset(dev, 0, sizeof(*dev));

    if (!s_bus) {
        const i2c_master_bus_config_t bus_config = {
            .i2c_port = port,
            .sda_io_num = sda,
            .scl_io_num = scl,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .intr_priority = 0,
            .trans_queue_depth = 0,
            .flags.enable_internal_pullup = true,
        };
        esp_err_t err = i2c_new_master_bus(&bus_config, &s_bus);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "I2C master bus creation failed (port=%d SDA=%d SCL=%d): %s",
                     (int)port, (int)sda, (int)scl, esp_err_to_name(err));
            s_bus = NULL;
            return -1;
        }
        s_bus_port = port;
        s_bus_sda = sda;
        s_bus_scl = scl;
    }

    const i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = clock_hz,
    };
    esp_err_t err = i2c_master_bus_add_device(s_bus, &device_config, &dev->device);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "PCF8574 device 0x%02X attach failed: %s",
                 address, esp_err_to_name(err));
        dev->device = NULL;
        return -1;
    }

    dev->port = port;
    dev->address = address;
    dev->initialized = 1;

    /* PCF8574 quasi-bidirectional pins must be written HIGH to act as inputs. */
    const uint8_t released = 0xFF;
    err = i2c_master_transmit(dev->device, &released, 1, 50);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "PCF8574 at 0x%02X did not acknowledge input-release write: %s",
                 address, esp_err_to_name(err));
        rh_pcf8574_deinit(dev);
        return -1;
    }

    ESP_LOGI(TAG, "PCF8574 at 0x%02X ready on I2C%d", address, (int)port);
    return 0;
}

int rh_pcf8574_read(rh_pcf8574_t *dev, uint8_t *levels)
{
    if (!dev || !dev->initialized || !dev->device || !levels)
        return -1;

    uint8_t value = 0xFF;
    if (i2c_master_receive(dev->device, &value, 1, 50) != ESP_OK)
        return -1;

    *levels = value;
    return 0;
}

void rh_pcf8574_deinit(rh_pcf8574_t *dev)
{
    if (!dev)
        return;

    if (dev->device) {
        (void)i2c_master_bus_rm_device(dev->device);
        dev->device = NULL;
    }
    dev->initialized = 0;
}
