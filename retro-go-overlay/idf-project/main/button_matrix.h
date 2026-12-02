#pragma once
#include <stdint.h>

/* Board-neutral 4x4 keypad scanner. Hardware supplies row-drive and
 * column-read callbacks. No GPIO numbers or ESP-IDF dependency are assumed.
 */
typedef int (*rh_matrix_drive_row_fn)(void *context, uint8_t row);
typedef int (*rh_matrix_read_columns_fn)(void *context, uint8_t *active_low_bits);
typedef struct {
    void *context;
    rh_matrix_drive_row_fn drive_row;
    rh_matrix_read_columns_fn read_columns;
} rh_button_matrix_io_t;

/* Returns 0 on success; output bit (row*4+column) is 1 when pressed. */
int rh_button_matrix_scan(const rh_button_matrix_io_t *io, uint16_t *pressed);
