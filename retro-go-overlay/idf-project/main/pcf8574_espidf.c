#include "pcf8574_espidf.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "esp_log.h"

static const char *TAG = "rh_pcf8574";

static int s_bus_ready;
static i2c_port_t s_bus_port;
static gpio_num_t s_bus_sda;
static gpio_num_t s_bus_scl;

int rh_pcf8574_init(rh_pcf8574_t *dev, i2c_port_t port,
                    gpio_num_t sda, gpio_num_t scl, uint8_t address,
                    uint32_t clock_hz)
{
    if (!dev || sda < 0 || scl < 0 || sda == scl ||
        address < 0x20 || address > 0x27 || clock_hz == 0)
        return -1;

    memset(dev, 0, sizeof(*dev));
    if (!s_bus_ready) {
        i2c_config_t cfg = {
            .mode = I2C_MODE_MASTER,
            .sda_io_num = sda,
            .scl_io_num = scl,
            .sda_pullup_en = GPIO_PULLUP_ENABLE,
            .scl_pullup_en = GPIO_PULLUP_ENABLE,
            .master.clk_speed = clock_hz
        };
        esp_err_t err = i2c_param_config(port, &cfg);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "I2C config failed on port %d (SDA=%d SCL=%d): %s",
                     (int)port, (int)sda, (int)scl, esp_err_to_name(err));
            return -1;
        }
        err = i2c_driver_install(port, I2C_MODE_MASTER, 0, 0, 0);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "I2C driver install failed on port %d: %s",
                     (int)port, esp_err_to_name(err));
            return -1;
        }
        s_bus_ready = 1;
        s_bus_port = port;
        s_bus_sda = sda;
        s_bus_scl = scl;
    } else if (s_bus_port != port || s_bus_sda != sda || s_bus_scl != scl) {
        ESP_LOGE(TAG, "I2C bus already claimed with different config (port=%d SDA=%d SCL=%d)",
                 (int)s_bus_port, (int)s_bus_sda, (int)s_bus_scl);
        return -1; /* This simple adapter owns one shared I2C bus. */
    }

    dev->port = port;
    dev->address = address;
    dev->initialized = 1;

    /* PCF8574 quasi-bidirectional pins must be written HIGH to act as inputs. */
    const uint8_t released = 0xFF;
    esp_err_t err = i2c_master_write_to_device(port, address, &released, 1,
                                               pdMS_TO_TICKS(50));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "PCF8574 at 0x%02X did not acknowledge input-release write: %s",
                 address, esp_err_to_name(err));
        dev->initialized = 0;
        return -1;
    }
    ESP_LOGI(TAG, "PCF8574 at 0x%02X ready on I2C%d", address, (int)port);
    return 0;
}

int rh_pcf8574_read(rh_pcf8574_t *dev, uint8_t *levels)
{
    if (!dev || !dev->initialized || !levels)
        return -1;
    uint8_t value = 0xFF;
    if (i2c_master_read_from_device(dev->port, dev->address, &value, 1,
                                    pdMS_TO_TICKS(50)) != ESP_OK)
        return -1;
    *levels = value;
    return 0;
}

void rh_pcf8574_deinit(rh_pcf8574_t *dev)
{
    if (dev)
        dev->initialized = 0;
}
