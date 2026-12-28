#ifndef TIMER_H
#define TIMER_H
#include "regs.h"
/* 1 ms tick from a general purpose timer */
void timer_init_1ms(tim_regs_t *t, uint32_t clock_hz);
void timer_irq(tim_regs_t *t); /* call this in the interrupt handler */
uint32_t millis(void);
int elapsed(uint32_t since, uint32_t ms); /* also right when the counter wraps after 49 days */
#endif
