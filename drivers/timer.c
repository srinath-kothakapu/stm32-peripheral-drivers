#include "timer.h"

static volatile uint32_t ticks;

void timer_init_1ms(tim_regs_t *t, uint32_t clock_hz)
{
    ticks = 0;
    t->CR1 = 0;
    t->PSC = clock_hz / 1000000u - 1u; /* counts microseconds */
    t->ARR = 1000u - 1u;
    t->EGR = 1u; /* load PSC and ARR now */
    t->SR = 0;   /* that also set the update flag, so clear it */
    t->DIER = 1u;
    t->CR1 = 1u;
}

void timer_irq(tim_regs_t *t)
{
    if (t->SR & 1u) {
        t->SR = ~1u;
        ticks++;
    }
}

uint32_t millis(void)
{
    return ticks;
}

int elapsed(uint32_t since, uint32_t ms)
{
    return millis() - since >= ms;
}
