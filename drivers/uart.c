#include "uart.h"

#define SR_ORE  (1u << 3)
#define SR_RXNE (1u << 5)
#define SR_TXE  (1u << 7)
#define TIMEOUT 100000u

void uart_init(uart_t *u, uart_regs_t *regs, uint32_t clock_hz, uint32_t baud)
{
    u->regs = regs;
    u->head = u->tail = u->lost = 0;
    regs->CR1 = 0;
    regs->BRR = (clock_hz + baud / 2) / baud; /* rounded to the nearest value */
    regs->CR1 = (1u << 13) | (1u << 5) | (1u << 3) | (1u << 2); /* UE, RXNEIE, TE, RE */
}

drv_status_t uart_putc(uart_t *u, char c)
{
    uint32_t n = TIMEOUT;
    while (!(u->regs->SR & SR_TXE))
        if (--n == 0)
            return DRV_TIMEOUT;
    u->regs->DR = (uint8_t)c;
    return DRV_OK;
}

drv_status_t uart_puts(uart_t *u, const char *s)
{
    drv_status_t r = DRV_OK;
    while (*s && r == DRV_OK)
        r = uart_putc(u, *s++);
    return r;
}

int uart_getc(uart_t *u)
{
    if (u->head == u->tail)
        return -1;
    int c = u->buf[u->tail % UART_RX_SIZE];
    u->tail++;
    return c;
}

void uart_irq(uart_t *u)
{
    uint32_t sr = u->regs->SR;
    if (!(sr & (SR_RXNE | SR_ORE)))
        return;
    uint8_t c = (uint8_t)u->regs->DR; /* reading SR and then DR also clears the overrun flag */
    if (sr & SR_ORE)
        u->lost++;
    if (!(sr & SR_RXNE))
        return;
    if (u->head - u->tail >= UART_RX_SIZE) {
        u->lost++; /* keep the old characters, drop the new one */
        return;
    }
    u->buf[u->head % UART_RX_SIZE] = c;
    u->head++;
}
