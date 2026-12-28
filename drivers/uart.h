#ifndef UART_H
#define UART_H
#include "regs.h"
#include "status.h"
#define UART_RX_SIZE 64 /* power of two */

typedef struct {
    uart_regs_t *regs;
    volatile uint8_t buf[UART_RX_SIZE];
    volatile uint32_t head, tail; /* head: written by the interrupt, tail: written by the main loop */
    volatile uint32_t lost;       /* characters that were lost, because the buffer or the UART was full */
} uart_t;

void uart_init(uart_t *u, uart_regs_t *regs, uint32_t clock_hz, uint32_t baud);
drv_status_t uart_putc(uart_t *u, char c);
drv_status_t uart_puts(uart_t *u, const char *s);
int uart_getc(uart_t *u); /* -1 if nothing was received */
void uart_irq(uart_t *u); /* call this in the interrupt handler */
#endif
