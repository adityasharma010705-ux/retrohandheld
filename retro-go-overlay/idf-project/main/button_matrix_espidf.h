#pragma once

#include "driver/gpio.h"
#include "button_matrix.h"

typedef struct {
    gpio_num_t row_pins[4];
    gpio_num_t column_pins[4];
    rh_button_matrix_io_t io;
    int pins_assigned;
    int initialized;
} rh_button_matrix_espidf_t;

/* Pin arrays are caller-supplied and must be verified for the exact board. */
int rh_button_matrix_espidf_init(rh_button_matrix_espidf_t *adapter,
                                 const gpio_num_t row_pins[4],
                                 const gpio_num_t column_pins[4]);
int rh_button_matrix_espidf_scan(rh_button_matrix_espidf_t *adapter,
                                 uint16_t *pressed);
void rh_button_matrix_espidf_deinit(rh_button_matrix_espidf_t *adapter);
