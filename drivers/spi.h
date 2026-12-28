#ifndef SPI_H
#define SPI_H
#include "regs.h"
#include "status.h"
#include <stddef.h>
/* Master, mode 0, 8 bit, MSB first. The caller switches the chip select pin. */
void spi_init(spi_regs_t *s, unsigned prescaler_bits); /* clock = f_pclk / 2^(bits + 1) */
/* tx may be NULL (sends 0xFF), rx may be NULL (throws the answer away) */
drv_status_t spi_transfer(spi_regs_t *s, const uint8_t *tx, uint8_t *rx, size_t len);
#endif
