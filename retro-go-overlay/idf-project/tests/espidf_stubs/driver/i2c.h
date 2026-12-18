#pragma once
#include <stdint.h>
#include <stddef.h>
#include "gpio.h"
typedef int i2c_port_t;
#define I2C_NUM_0 0
#define I2C_NUM_1 1
#define I2C_MODE_MASTER 1
typedef struct {
    int mode;
    gpio_num_t sda_io_num;
    gpio_num_t scl_io_num;
    int sda_pullup_en;
    int scl_pullup_en;
    struct { uint32_t clk_speed; } master;
} i2c_config_t;
typedef int esp_err_t;
#define ESP_OK 0
esp_err_t i2c_param_config(i2c_port_t port, const i2c_config_t *config);
esp_err_t i2c_driver_install(i2c_port_t port, int mode, int rx_buf, int tx_buf, int flags);
esp_err_t i2c_master_write_to_device(i2c_port_t port, uint8_t address, const uint8_t *data, size_t size, int ticks);
esp_err_t i2c_master_read_from_device(i2c_port_t port, uint8_t address, uint8_t *data, size_t size, int ticks);
