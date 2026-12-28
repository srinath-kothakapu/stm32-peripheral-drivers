#include "i2c.h"

#define CR1_PE    (1u << 0)
#define CR1_START (1u << 8)
#define CR1_STOP  (1u << 9)
#define CR1_ACK   (1u << 10)
#define CR1_POS   (1u << 11)
#define CR1_SWRST (1u << 15)
#define SR1_SB    (1u << 0)
#define SR1_ADDR  (1u << 1)
#define SR1_BTF   (1u << 2)
#define SR1_RXNE  (1u << 6)
#define SR1_TXE   (1u << 7)
#define SR1_BERR  (1u << 8)
#define SR1_ARLO  (1u << 9)
#define SR1_AF    (1u << 10)
#define SR2_BUSY  (1u << 1)
#define TIMEOUT   100000u

void i2c_init(i2c_regs_t *i, uint32_t pclk_hz)
{
    uint32_t mhz = pclk_hz / 1000000u;
    i->CR1 = CR1_SWRST; /* also clears a BUSY flag that is stuck after a reset during a transfer */
    i->CR1 = 0;
    i->CR2 = mhz;
    i->CCR = pclk_hz / (2u * 100000u);
    i->TRISE = mhz + 1u; /* 1000 ns rise time */
    i->CR1 = CR1_PE;
}

/* After an error: send a stop, clear the flags, so the next transfer starts clean. */
static drv_status_t fail(i2c_regs_t *i, drv_status_t why)
{
    i->CR1 = (i->CR1 | CR1_STOP) & ~(CR1_ACK | CR1_POS);
    i->SR1 = i->SR1 & ~(SR1_AF | SR1_BERR | SR1_ARLO);
    return why;
}

static drv_status_t wait(i2c_regs_t *i, uint32_t flag)
{
    for (uint32_t n = TIMEOUT; n; n--) {
        uint32_t sr = i->SR1;
        if (sr & SR1_AF)
            return fail(i, DRV_NACK);
        if (sr & (SR1_BERR | SR1_ARLO))
            return fail(i, DRV_BUS_ERROR);
        if (sr & flag)
            return DRV_OK;
    }
    return fail(i, DRV_TIMEOUT);
}

static drv_status_t start(i2c_regs_t *i, uint8_t addr, unsigned read)
{
    uint32_t n = TIMEOUT;
    while (i->SR2 & SR2_BUSY)
        if (--n == 0)
            return fail(i, DRV_TIMEOUT);
    i->CR1 |= CR1_START;
    drv_status_t r = wait(i, SR1_SB);
    if (r != DRV_OK)
        return r;
    i->DR = ((uint32_t)addr << 1) | read;
    return wait(i, SR1_ADDR);
}

drv_status_t i2c_write(i2c_regs_t *i, uint8_t addr, const uint8_t *data, size_t len)
{
    if (addr > 0x7F || (len && !data))
        return DRV_BAD_ARG;
    drv_status_t r = start(i, addr, 0);
    if (r != DRV_OK)
        return r;
    (void)i->SR2; /* clears ADDR */
    for (size_t k = 0; k < len; k++) {
        if ((r = wait(i, SR1_TXE)) != DRV_OK)
            return r;
        i->DR = data[k];
    }
    if (len && (r = wait(i, SR1_BTF)) != DRV_OK)
        return r;
    i->CR1 |= CR1_STOP;
    return DRV_OK;
}

/* The last bytes need a special order on the F4, see "Master receiver" in the reference manual:
   NACK and STOP have to be set before the last byte has arrived. */
drv_status_t i2c_read(i2c_regs_t *i, uint8_t addr, uint8_t *data, size_t len)
{
    if (addr > 0x7F || !len || !data)
        return DRV_BAD_ARG;
    i->CR1 = (i->CR1 & ~CR1_POS) | CR1_ACK;
    if (len == 2)
        i->CR1 |= CR1_POS;
    drv_status_t r = start(i, addr, 1);
    if (r != DRV_OK)
        return r;

    if (len == 1) {
        i->CR1 &= ~CR1_ACK;
        (void)i->SR2;
        i->CR1 |= CR1_STOP;
        if ((r = wait(i, SR1_RXNE)) != DRV_OK)
            return r;
        data[0] = (uint8_t)i->DR;
        return DRV_OK;
    }
    if (len == 2) {
        (void)i->SR2;
        i->CR1 &= ~CR1_ACK;
        if ((r = wait(i, SR1_BTF)) != DRV_OK)
            return r;
        i->CR1 |= CR1_STOP;
        data[0] = (uint8_t)i->DR;
        data[1] = (uint8_t)i->DR;
        i->CR1 &= ~CR1_POS;
        return DRV_OK;
    }
    (void)i->SR2;
    size_t k = 0;
    while (len - k > 3) {
        if ((r = wait(i, SR1_RXNE)) != DRV_OK)
            return r;
        data[k++] = (uint8_t)i->DR;
    }
    if ((r = wait(i, SR1_BTF)) != DRV_OK) /* byte N-2 in DR, N-1 in the shift register */
        return r;
    i->CR1 &= ~CR1_ACK;
    data[k++] = (uint8_t)i->DR;
    if ((r = wait(i, SR1_BTF)) != DRV_OK)
        return r;
    i->CR1 |= CR1_STOP;
    data[k++] = (uint8_t)i->DR;
    data[k] = (uint8_t)i->DR;
    return DRV_OK;
}
