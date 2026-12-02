#include "mcp23017.h"

#define REG_IODIRA 0x00
#define REG_IODIRB 0x01
#define REG_GPPUA  0x0C
#define REG_GPPUB  0x0D
#define REG_GPIOA  0x12
#define REG_GPIOB  0x13

int rh_mcp23017_configure_inputs(const rh_mcp23017_io_t *io)
{
    if (!io || !io->write_reg) return -1;
    if (io->write_reg(io->context, REG_IODIRA, 0xFF) != 0) return -2;
    if (io->write_reg(io->context, REG_IODIRB, 0xFF) != 0) return -2;
    if (io->write_reg(io->context, REG_GPPUA, 0xFF) != 0) return -2;
    if (io->write_reg(io->context, REG_GPPUB, 0xFF) != 0) return -2;
    return 0;
}

int rh_mcp23017_read_buttons(const rh_mcp23017_io_t *io, uint16_t *pressed)
{
    uint8_t a = 0, b = 0;
    if (!io || !io->read_reg || !pressed) return -1;
    if (io->read_reg(io->context, REG_GPIOA, &a) != 0) return -2;
    if (io->read_reg(io->context, REG_GPIOB, &b) != 0) return -2;
    *pressed = (uint16_t)~((uint16_t)a | ((uint16_t)b << 8));
    return 0;
}
