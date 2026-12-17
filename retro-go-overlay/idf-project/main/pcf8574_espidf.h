#pragma once
#include <stdint.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"

typedef struct {
    i2c_port_t port;
    i2c_master_dev_handle_t device;
    uint8_t address;
    int initialized;
} rh_pcf8574_t;

int rh_pcf8574_init(rh_pcf8574_t *dev, i2c_port_t port,
                    gpio_num_t sda, gpio_num_t scl, uint8_t address,
                    uint32_t clock_hz);
int rh_pcf8574_read(rh_pcf8574_t *dev, uint8_t *levels);
void rh_pcf8574_deinit(rh_pcf8574_t *dev);
