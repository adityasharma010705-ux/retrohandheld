#include "mcp23017.h"
#include <assert.h>
#include <stdint.h>

typedef struct { uint8_t regs[32]; int writes; int fail; } fake_t;
static int write_reg(void *ctx, uint8_t reg, uint8_t value)
{
    fake_t *f = ctx; if (f->fail) return -1;
    f->regs[reg] = value; f->writes++; return 0;
}
static int read_reg(void *ctx, uint8_t reg, uint8_t *value)
{
    fake_t *f = ctx; if (f->fail) return -1;
    *value = f->regs[reg]; return 0;
}
int main(void)
{
    fake_t f = {0}; rh_mcp23017_io_t io = {&f, write_reg, read_reg};
    assert(rh_mcp23017_configure_inputs(&io) == 0);
    assert(f.writes == 4);
    assert(f.regs[0x00] == 0xFF && f.regs[0x01] == 0xFF);
    assert(f.regs[0x0C] == 0xFF && f.regs[0x0D] == 0xFF);
    f.regs[0x12] = 0xFE; f.regs[0x13] = 0xFD;
    uint16_t pressed = 0;
    assert(rh_mcp23017_read_buttons(&io, &pressed) == 0);
    assert(pressed == 0x0201);
    f.fail = 1;
    assert(rh_mcp23017_configure_inputs(&io) == -2);
    assert(rh_mcp23017_read_buttons(&io, &pressed) == -2);
    assert(rh_mcp23017_read_buttons(0, &pressed) == -1);
    return 0;
}
