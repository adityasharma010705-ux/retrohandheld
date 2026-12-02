#include "button_matrix_espidf.h"

#include <string.h>

#include "esp_rom_sys.h"

static int drive_row(void *context, uint8_t selected_row)
{
    rh_button_matrix_espidf_t *adapter = context;
    if (!adapter || selected_row >= 4) return -1;

    for (uint8_t row = 0; row < 4; ++row) {
        if (gpio_set_level(adapter->row_pins[row], row == selected_row ? 0 : 1) != ESP_OK)
            return -1;
    }
    esp_rom_delay_us(3);
    return 0;
}

static int read_columns(void *context, uint8_t *active_low_bits)
{
    rh_button_matrix_espidf_t *adapter = context;
    if (!adapter || !active_low_bits) return -1;

    uint8_t bits = 0;
    for (uint8_t column = 0; column < 4; ++column) {
        const int level = gpio_get_level(adapter->column_pins[column]);
        if (level < 0) return -1;
        if (level == 0) bits |= (uint8_t)(1U << column);
    }
    *active_low_bits = bits;
    return 0;
}

int rh_button_matrix_espidf_init(rh_button_matrix_espidf_t *adapter,
                                 const gpio_num_t row_pins[4],
                                 const gpio_num_t column_pins[4])
{
    if (!adapter || !row_pins || !column_pins) return -1;
    memset(adapter, 0, sizeof(*adapter));

    gpio_num_t all_pins[8];
    for (size_t i = 0; i < 4; ++i) {
        if (row_pins[i] < 0 || row_pins[i] >= GPIO_NUM_MAX ||
            column_pins[i] < 0 || column_pins[i] >= GPIO_NUM_MAX) return -1;
        adapter->row_pins[i] = row_pins[i];
        adapter->column_pins[i] = column_pins[i];
        all_pins[i] = row_pins[i];
        all_pins[i + 4] = column_pins[i];
    }
    for (size_t i = 0; i < 8; ++i) {
        for (size_t j = i + 1; j < 8; ++j) {
            if (all_pins[i] == all_pins[j]) return -1;
        }
    }

    adapter->pins_assigned = 1;

    gpio_config_t rows = {
        .pin_bit_mask = 0,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config_t columns = {
        .pin_bit_mask = 0,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    for (size_t i = 0; i < 4; ++i) {
        rows.pin_bit_mask |= 1ULL << adapter->row_pins[i];
        columns.pin_bit_mask |= 1ULL << adapter->column_pins[i];
    }

    if (gpio_config(&rows) != ESP_OK || gpio_config(&columns) != ESP_OK) {
        rh_button_matrix_espidf_deinit(adapter);
        return -1;
    }

    for (size_t i = 0; i < 4; ++i) {
        if (gpio_set_level(adapter->row_pins[i], 1) != ESP_OK) {
            rh_button_matrix_espidf_deinit(adapter);
            return -1;
        }
    }

    adapter->io.context = adapter;
    adapter->io.drive_row = drive_row;
    adapter->io.read_columns = read_columns;
    adapter->initialized = 1;
    return 0;
}

int rh_button_matrix_espidf_scan(rh_button_matrix_espidf_t *adapter,
                                 uint16_t *pressed)
{
    if (!adapter || !adapter->initialized) return -1;
    const int result = rh_button_matrix_scan(&adapter->io, pressed);
    for (size_t i = 0; i < 4; ++i) {
        if (gpio_set_level(adapter->row_pins[i], 1) != ESP_OK) return -1;
    }
    return result;
}

void rh_button_matrix_espidf_deinit(rh_button_matrix_espidf_t *adapter)
{
    if (!adapter) return;
    if (adapter->pins_assigned) {
        for (size_t i = 0; i < 4; ++i) {
            (void)gpio_reset_pin(adapter->row_pins[i]);
            (void)gpio_reset_pin(adapter->column_pins[i]);
        }
        adapter->pins_assigned = 0;
    }
    adapter->initialized = 0;
}
