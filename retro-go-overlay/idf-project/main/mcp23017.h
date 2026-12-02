#pragma once
#include <stdint.h>

/* Portable MCP23017 input helper. The caller supplies register-level I2C
 * callbacks; this module does not select pins, initialize I2C, or touch GPIO.
 */
typedef int (*rh_mcp23017_write_reg_fn)(void *context, uint8_t reg, uint8_t value);
typedef int (*rh_mcp23017_read_reg_fn)(void *context, uint8_t reg, uint8_t *value);

typedef struct {
    void *context;
    rh_mcp23017_write_reg_fn write_reg;
    rh_mcp23017_read_reg_fn read_reg;
} rh_mcp23017_io_t;

/* Configure all 16 pins as inputs with internal pull-ups. */
int rh_mcp23017_configure_inputs(const rh_mcp23017_io_t *io);
/* Read GPIOA/B as a 16-bit active-low button bitmap. Returns 0 on success. */
int rh_mcp23017_read_buttons(const rh_mcp23017_io_t *io, uint16_t *pressed);
