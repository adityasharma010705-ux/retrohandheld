#include "button_matrix.h"

int rh_button_matrix_scan(const rh_button_matrix_io_t *io, uint16_t *pressed)
{
    uint16_t result = 0;
    if (!io || !io->drive_row || !io->read_columns || !pressed) return -1;
    for (uint8_t row = 0; row < 4; ++row) {
        uint8_t columns = 0;
        if (io->drive_row(io->context, row) != 0) return -2;
        if (io->read_columns(io->context, &columns) != 0) return -3;
        for (uint8_t column = 0; column < 4; ++column) {
            if ((columns & (uint8_t)(1u << column)) != 0)
                result |= (uint16_t)(1u << (row * 4u + column));
        }
    }
    *pressed = result;
    return 0;
}
