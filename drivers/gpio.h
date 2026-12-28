#ifndef GPIO_H
#define GPIO_H
#include "regs.h"
typedef enum { GPIO_INPUT = 0, GPIO_OUTPUT = 1, GPIO_ALT = 2, GPIO_ANALOG = 3 } gpio_mode_t;
typedef enum { GPIO_NOPULL = 0, GPIO_PULLUP = 1, GPIO_PULLDOWN = 2 } gpio_pull_t;

void gpio_init(gpio_regs_t *g, unsigned pin, gpio_mode_t mode, gpio_pull_t pull, int open_drain);
void gpio_alt(gpio_regs_t *g, unsigned pin, unsigned af);
void gpio_write(gpio_regs_t *g, unsigned pin, int high);
int gpio_read(const gpio_regs_t *g, unsigned pin);
void gpio_toggle(gpio_regs_t *g, unsigned pin);
#endif
