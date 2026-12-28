#ifndef I2C_H
#define I2C_H
#include "regs.h"
#include "status.h"
#include <stddef.h>
/* Master, 100 kHz, 7-bit addresses. */
void i2c_init(i2c_regs_t *i, uint32_t pclk_hz);
drv_status_t i2c_write(i2c_regs_t *i, uint8_t addr, const uint8_t *data, size_t len);
drv_status_t i2c_read(i2c_regs_t *i, uint8_t addr, uint8_t *data, size_t len);
#endif
