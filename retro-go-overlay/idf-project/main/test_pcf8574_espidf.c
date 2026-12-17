#include "pcf8574_espidf.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int bus_calls, add_calls, write_calls, read_calls, remove_calls;
static i2c_master_bus_config_t captured_bus_config;
static i2c_device_config_t captured_device_config;
static uint8_t last_write_value;
static uint8_t read_values[2] = {0xFE, 0xFD};
static int fail_read_address = -1;
static int fail_write_address = -1;
static int next_address;

esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *config,
                             i2c_master_bus_handle_t *ret_bus)
{
    ++bus_calls;
    captured_bus_config = *config;
    *ret_bus = (void *)0x100;
    return ESP_OK;
}

esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus,
                                    const i2c_device_config_t *config,
                                    i2c_master_dev_handle_t *ret_device)
{
    assert(bus == (void *)0x100);
    ++add_calls;
    captured_device_config = *config;
    next_address = config->device_address;
    *ret_device = (void *)(uintptr_t)(config->device_address + 1);
    return ESP_OK;
}

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t device,
                              const uint8_t *data, size_t size, int timeout)
{
    assert(size == 1 && timeout == 50);
    ++write_calls;
    last_write_value = data[0];
    const int address = (int)(uintptr_t)device - 1;
    return address == fail_write_address ? -1 : ESP_OK;
}

esp_err_t i2c_master_receive(i2c_master_dev_handle_t device,
                             uint8_t *data, size_t size, int timeout)
{
    assert(size == 1 && timeout == 50);
    ++read_calls;
    const int address = (int)(uintptr_t)device - 1;
    if (address == fail_read_address)
        return -1;
    *data = address == 0x20 ? read_values[0] : read_values[1];
    return ESP_OK;
}

esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t device)
{
    assert(device != NULL);
    ++remove_calls;
    return ESP_OK;
}

int main(void)
{
    rh_pcf8574_t first, second;
    uint8_t levels = 0;

    assert(rh_pcf8574_init(&first, I2C_NUM_0, 14, 18, 0x20, 100000) == 0);
    assert(bus_calls == 1 && add_calls == 1 && write_calls == 1);
    assert(captured_bus_config.sda_io_num == 14 && captured_bus_config.scl_io_num == 18);
    assert(captured_bus_config.i2c_port == I2C_NUM_0);
    assert(captured_device_config.scl_speed_hz == 100000);
    assert(captured_device_config.device_address == 0x20);
    assert(last_write_value == 0xFF);

    assert(rh_pcf8574_init(&second, I2C_NUM_0, 14, 18, 0x21, 100000) == 0);
    assert(bus_calls == 1 && add_calls == 2 && write_calls == 2);
    assert(captured_device_config.device_address == 0x21);
    assert(last_write_value == 0xFF);

    assert(rh_pcf8574_read(&first, &levels) == 0 && levels == 0xFE);
    assert(rh_pcf8574_read(&second, &levels) == 0 && levels == 0xFD);
    assert(read_calls == 2);

    levels = 0xA5;
    fail_read_address = 0x21;
    assert(rh_pcf8574_read(&second, &levels) != 0 && levels == 0xA5);
    assert(rh_pcf8574_read(NULL, &levels) != 0);
    assert(rh_pcf8574_read(&first, NULL) != 0);
    assert(rh_pcf8574_init(NULL, I2C_NUM_0, 14, 18, 0x20, 100000) != 0);
    assert(rh_pcf8574_init(&first, I2C_NUM_0, 14, 14, 0x20, 100000) != 0);
    assert(rh_pcf8574_init(&first, I2C_NUM_0, 14, 18, 0x28, 100000) != 0);
    assert(rh_pcf8574_init(&first, I2C_NUM_0, 14, 18, 0x20, 0) != 0);
    assert(rh_pcf8574_init(&first, I2C_NUM_0, 6, 18, 0x22, 100000) != 0);
    assert(bus_calls == 1 && add_calls == 2);

    rh_pcf8574_deinit(&first);
    fail_write_address = 0x23;
    assert(rh_pcf8574_init(&first, I2C_NUM_0, 14, 18, 0x23, 100000) != 0);
    assert(rh_pcf8574_read(&first, &levels) != 0);
    assert(remove_calls == 1);

    rh_pcf8574_deinit(&first);
    rh_pcf8574_deinit(&second);
    assert(rh_pcf8574_read(&first, &levels) != 0);
    assert(remove_calls == 3);
    puts("PCF8574 ESP-IDF new I2C master adapter host test passed");
    return 0;
}
