#include "gpio.h"

static void set_field(reg_t *r, unsigned pos, unsigned width, uint32_t value)
{
    uint32_t mask = ((1u << width) - 1u) << pos;
    *r = (*r & ~mask) | ((value << pos) & mask);
}

void gpio_init(gpio_regs_t *g, unsigned pin, gpio_mode_t mode, gpio_pull_t pull, int open_drain)
{
    set_field(&g->OTYPER, pin, 1, open_drain ? 1 : 0);
    set_field(&g->PUPDR, pin * 2, 2, pull);
    set_field(&g->OSPEEDR, pin * 2, 2, 1);
    set_field(&g->MODER, pin * 2, 2, mode); /* last, so the pin never drives with a wrong setting */
}

void gpio_alt(gpio_regs_t *g, unsigned pin, unsigned af)
{
    set_field(&g->AFR[pin / 8], (pin % 8) * 4, 4, af);
}

void gpio_write(gpio_regs_t *g, unsigned pin, int high)
{
    g->BSRR = 1u << (high ? pin : pin + 16); /* one write, so an interrupt can't get in between */
}

int gpio_read(const gpio_regs_t *g, unsigned pin)
{
    return (g->IDR >> pin) & 1u;
}

void gpio_toggle(gpio_regs_t *g, unsigned pin)
{
    gpio_write(g, pin, !((g->ODR >> pin) & 1u));
}
