#include "pcf8574_espidf.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int config_calls, install_calls, write_calls, read_calls;
static i2c_config_t captured_config;
static i2c_port_t captured_port;
static uint8_t captured_address, last_write_value;
static int fail_config, fail_install, fail_write_address = -1, fail_read_address = -1;

esp_err_t i2c_param_config(i2c_port_t port, const i2c_config_t *config)
{
    ++config_calls;
    captured_port = port;
    captured_config = *config;
    return fail_config ? -1 : ESP_OK;
}

esp_err_t i2c_driver_install(i2c_port_t port, int mode, int rx_buf, int tx_buf, int flags)
{
    (void)rx_buf; (void)tx_buf; (void)flags;
    assert(port == captured_port && mode == I2C_MODE_MASTER);
    ++install_calls;
    return fail_install ? -1 : ESP_OK;
}

esp_err_t i2c_master_write_to_device(i2c_port_t port, uint8_t address,
                                     const uint8_t *data, size_t size, int ticks)
{
    assert(port == captured_port && size == 1 && ticks > 0);
    ++write_calls;
    captured_address = address;
    last_write_value = data[0];
    return address == fail_write_address ? -1 : ESP_OK;
}

esp_err_t i2c_master_read_from_device(i2c_port_t port, uint8_t address,
                                      uint8_t *data, size_t size, int ticks)
{
    assert(port == captured_port && size == 1 && ticks > 0);
    ++read_calls;
    if (address == fail_read_address)
        return -1;
    *data = address == 0x20 ? 0xFE : 0xFD;
    return ESP_OK;
}

int main(void)
{
    rh_pcf8574_t first, second;
    uint8_t levels = 0;

    assert(rh_pcf8574_init(&first, I2C_NUM_0, 6, 21, 0x20, 100000) == 0);
    assert(config_calls == 1 && install_calls == 1 && write_calls == 1);
    assert(captured_config.mode == I2C_MODE_MASTER);
    assert(captured_config.sda_io_num == 6 && captured_config.scl_io_num == 21);
    assert(captured_config.sda_pullup_en == GPIO_PULLUP_ENABLE);
    assert(captured_config.scl_pullup_en == GPIO_PULLUP_ENABLE);
    assert(captured_config.master.clk_speed == 100000);
    assert(captured_address == 0x20 && last_write_value == 0xFF);

    assert(rh_pcf8574_init(&second, I2C_NUM_0, 6, 21, 0x21, 100000) == 0);
    assert(config_calls == 1 && install_calls == 1 && write_calls == 2);
    assert(captured_address == 0x21 && last_write_value == 0xFF);

    assert(rh_pcf8574_read(&first, &levels) == 0 && levels == 0xFE);
    assert(rh_pcf8574_read(&second, &levels) == 0 && levels == 0xFD);
    assert(read_calls == 2);

    levels = 0xA5;
    fail_read_address = 0x21;
    assert(rh_pcf8574_read(&second, &levels) != 0 && levels == 0xA5);
    assert(rh_pcf8574_read(NULL, &levels) != 0);
    assert(rh_pcf8574_read(&first, NULL) != 0);
    assert(rh_pcf8574_init(NULL, I2C_NUM_0, 6, 21, 0x20, 100000) != 0);
    assert(rh_pcf8574_init(&first, I2C_NUM_0, 6, 6, 0x20, 100000) != 0);
    assert(rh_pcf8574_init(&first, I2C_NUM_0, 6, 21, 0x28, 100000) != 0);
    assert(rh_pcf8574_init(&first, I2C_NUM_0, 6, 21, 0x20, 0) != 0);

    assert(rh_pcf8574_init(&first, I2C_NUM_1, 6, 21, 0x22, 100000) != 0);
    assert(config_calls == 1 && install_calls == 1);

    rh_pcf8574_deinit(&first);
    rh_pcf8574_deinit(&second);
    assert(rh_pcf8574_read(&first, &levels) != 0);

    puts("PCF8574 ESP-IDF legacy I2C adapter host test passed");
    return 0;
}
