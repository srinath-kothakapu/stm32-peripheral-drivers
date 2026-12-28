/* Small console on USART2 (ST-LINK USB port, 115200 baud) that uses all drivers. NUCLEO-F446RE. */
#include "../drivers/gpio.h"
#include "../drivers/spi.h"
#include "../drivers/timer.h"
#include "../drivers/uart.h"
#include "si7021.h"
#include <string.h>

#define CLOCK_HZ 16000000u /* internal oscillator, no PLL */
#define LED 5              /* PA5 */
#define FLASH_CS 6         /* PB6 */

static uart_t uart;

void USART2_IRQHandler(void) { uart_irq(&uart); }
void TIM2_IRQHandler(void) { timer_irq(TIM2); }

static void put_uint(uint32_t v)
{
    char b[11];
    int i = 10;
    b[10] = 0;
    do {
        b[--i] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    uart_puts(&uart, &b[i]);
}

static void put_hex(uint8_t v)
{
    uart_putc(&uart, "0123456789ABCDEF"[v >> 4]);
    uart_putc(&uart, "0123456789ABCDEF"[v & 15]);
}

static void put_error(const char *what, drv_status_t r)
{
    static const char *const names[] = {"ok", "timeout", "no answer", "bus error", "bad argument", "wrong checksum"};
    uart_puts(&uart, what);
    uart_puts(&uart, ": error, ");
    uart_puts(&uart, names[r]);
    uart_puts(&uart, "\r\n");
}

static void cmd_temp(void)
{
    int32_t t = 0;
    drv_status_t r = si7021_start(I2C1);
    if (r == DRV_OK) {
        uint32_t t0 = millis();
        do { /* the sensor answers with NACK until the measurement is finished, at most 10.8 ms */
            r = si7021_fetch(I2C1, &t);
        } while (r == DRV_NACK && !elapsed(t0, 25));
    }
    if (r != DRV_OK) {
        put_error("temp", r);
        return;
    }
    uart_puts(&uart, "temp: ");
    if (t < 0) {
        uart_putc(&uart, '-');
        t = -t;
    }
    put_uint((uint32_t)t / 100);
    uart_putc(&uart, '.');
    put_uint((uint32_t)t % 100 / 10);
    put_uint((uint32_t)t % 10);
    uart_puts(&uart, " C\r\n");
}

static drv_status_t flash(const uint8_t *cmd, size_t n, const uint8_t *tx, uint8_t *rx, size_t len)
{
    gpio_write(GPIOB, FLASH_CS, 0);
    drv_status_t r = spi_transfer(SPI1, cmd, NULL, n);
    if (r == DRV_OK && len)
        r = spi_transfer(SPI1, tx, rx, len);
    gpio_write(GPIOB, FLASH_CS, 1);
    return r;
}

static void cmd_id(void)
{
    uint8_t id[3], c = 0x9F;
    drv_status_t r = flash(&c, 1, NULL, id, 3);
    if (r != DRV_OK) {
        put_error("flash", r);
        return;
    }
    uart_puts(&uart, "flash id: ");
    for (int i = 0; i < 3; i++)
        put_hex(id[i]);
    uart_puts(&uart, "\r\n");
}

/* Writes 16 bytes and reads them back. */
static void cmd_flash(void)
{
    static const uint8_t wren = 0x06, rdsr = 0x05, prog[4] = {0x02, 0, 0x10, 0}, rd[4] = {0x03, 0, 0x10, 0};
    static const uint8_t data[16] = "peripheral test";
    uint8_t back[16] = {0}, st = 1;
    drv_status_t r = flash(&wren, 1, NULL, NULL, 0);
    if (r == DRV_OK)
        r = flash(prog, 4, data, NULL, 16);
    for (uint32_t t0 = millis(); r == DRV_OK && (st & 1);) {
        r = flash(&rdsr, 1, NULL, &st, 1);
        if (elapsed(t0, 20))
            r = DRV_TIMEOUT;
    }
    if (r == DRV_OK)
        r = flash(rd, 4, NULL, back, 16);
    if (r != DRV_OK)
        put_error("flash", r);
    else
        uart_puts(&uart, memcmp(data, back, 16) ? "flash: wrong data\r\n" : "flash: 16 bytes written and read back\r\n");
}

static void run(const char *s)
{
    if (!strcmp(s, "temp")) {
        cmd_temp();
    } else if (!strcmp(s, "id")) {
        cmd_id();
    } else if (!strcmp(s, "flash")) {
        cmd_flash();
    } else if (!strcmp(s, "led")) {
        gpio_toggle(GPIOA, LED);
        uart_puts(&uart, "led: toggled\r\n");
    } else if (!strcmp(s, "time")) {
        uart_puts(&uart, "time: ");
        put_uint(millis());
        uart_puts(&uart, " ms, lost characters: ");
        put_uint(uart.lost);
        uart_puts(&uart, "\r\n");
    } else {
        uart_puts(&uart, "commands: temp id flash led time\r\n");
    }
}

static void board_init(void)
{
    RCC_AHB1ENR |= 3u;               /* GPIOA, GPIOB */
    RCC_APB1ENR |= (1u << 0) | (1u << 17) | (1u << 21); /* TIM2, USART2, I2C1 */
    RCC_APB2ENR |= 1u << 12;         /* SPI1 */
    (void)RCC_APB2ENR;               /* the clock needs a moment before the first access */

    gpio_init(GPIOA, LED, GPIO_OUTPUT, GPIO_NOPULL, 0);
    for (unsigned p = 2; p <= 3; p++) { /* USART2 */
        gpio_alt(GPIOA, p, 7);
        gpio_init(GPIOA, p, GPIO_ALT, GPIO_PULLUP, 0);
    }
    for (unsigned p = 8; p <= 9; p++) { /* I2C1, open drain */
        gpio_alt(GPIOB, p, 4);
        gpio_init(GPIOB, p, GPIO_ALT, GPIO_PULLUP, 1);
    }
    for (unsigned p = 3; p <= 5; p++) { /* SPI1 */
        gpio_alt(GPIOB, p, 5);
        gpio_init(GPIOB, p, GPIO_ALT, GPIO_NOPULL, 0);
    }
    gpio_write(GPIOB, FLASH_CS, 1);
    gpio_init(GPIOB, FLASH_CS, GPIO_OUTPUT, GPIO_NOPULL, 0);

    uart_init(&uart, USART2, CLOCK_HZ, 115200);
    i2c_init(I2C1, CLOCK_HZ);
    spi_init(SPI1, 2); /* 2 MHz */
    timer_init_1ms(TIM2, CLOCK_HZ);
    NVIC_ISER[28 / 32] = 1u << (28 % 32); /* TIM2 */
    NVIC_ISER[38 / 32] = 1u << (38 % 32); /* USART2 */
}

int main(void)
{
    char line[16];
    size_t n = 0;
    board_init();
    uart_puts(&uart, "\r\nready\r\n");
    for (;;) {
        int c = uart_getc(&uart);
        if (c < 0) {
            __asm volatile("wfi"); /* sleep until the next interrupt */
        } else if (c == '\r' || c == '\n') {
            line[n] = 0;
            if (n)
                run(line);
            n = 0;
        } else if (n < sizeof line - 1) {
            line[n++] = (char)c;
        }
    }
}
