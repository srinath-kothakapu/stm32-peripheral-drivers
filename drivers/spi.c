#include "spi.h"

#define SR_RXNE (1u << 0)
#define SR_TXE  (1u << 1)
#define SR_BSY  (1u << 7)
#define TIMEOUT 100000u

static drv_status_t wait(spi_regs_t *s, uint32_t flag, uint32_t want)
{
    for (uint32_t n = TIMEOUT; n; n--)
        if ((s->SR & flag) == want)
            return DRV_OK;
    return DRV_TIMEOUT;
}

void spi_init(spi_regs_t *s, unsigned prescaler_bits)
{
    s->CR1 = 0;
    s->CR2 = 0;
    s->CR1 = (1u << 9) | (1u << 8) | ((prescaler_bits & 7u) << 3) | (1u << 2); /* SSM, SSI, BR, MSTR */
    s->CR1 |= 1u << 6;                                                         /* SPE */
}

drv_status_t spi_transfer(spi_regs_t *s, const uint8_t *tx, uint8_t *rx, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        if (wait(s, SR_TXE, SR_TXE) != DRV_OK)
            return DRV_TIMEOUT;
        *(volatile uint8_t *)&s->DR = tx ? tx[i] : 0xFF;
        if (wait(s, SR_RXNE, SR_RXNE) != DRV_OK)
            return DRV_TIMEOUT;
        uint8_t in = *(volatile uint8_t *)&s->DR;
        if (rx)
            rx[i] = in;
    }
    return wait(s, SR_BSY, 0); /* only then may the caller release the chip select */
}
