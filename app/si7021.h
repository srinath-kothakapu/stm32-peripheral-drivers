#ifndef SI7021_H
#define SI7021_H
#include "../drivers/i2c.h"
#define SI7021_ADDR 0x40
uint8_t si7021_crc(const uint8_t *data, size_t len);
int32_t si7021_to_centi(uint16_t raw); /* 0.01 degC */
drv_status_t si7021_start(i2c_regs_t *i);
drv_status_t si7021_fetch(i2c_regs_t *i, int32_t *centi); /* DRV_NACK: not ready yet */
#endif
