/* Runs the drivers on the PC. The registers are plain memory, so each test can set flags and check what was written. */
#include "../../app/si7021.h"
#include "../../drivers/gpio.h"
#include "../../drivers/spi.h"
#include "../../drivers/timer.h"
#include "../../drivers/uart.h"
#include <stdio.h>
#include <string.h>

static int failed, bad;
#define CHECK(x) do { if (!(x)) { printf("    line %d: %s\n", __LINE__, #x); bad = 1; } } while (0)
#define RUN(id, text, f) do { bad = 0; f(); printf("%s | %s | %s\n", id, bad ? "FAIL" : "PASS", text); failed += bad; } while (0)

static void gpio_mode(void)
{
    gpio_regs_t g;
    memset(&g, 0xFF, sizeof g);
    gpio_init(&g, 5, GPIO_OUTPUT, GPIO_NOPULL, 0);
    CHECK(g.MODER == 0xFFFFF7FFu); /* only bits 10 and 11 may change */
    CHECK(g.PUPDR == 0xFFFFF3FFu);
    CHECK(g.OTYPER == 0xFFFFFFDFu);
}
static void gpio_af(void)
{
    gpio_regs_t g = {0};
    gpio_alt(&g, 3, 7);
    gpio_alt(&g, 9, 4);
    CHECK(g.AFR[0] == 0x7000u && g.AFR[1] == 0x40u);
}
static void gpio_set(void)
{
    gpio_regs_t g = {0};
    gpio_write(&g, 15, 1);
    CHECK(g.BSRR == 1u << 15);
    gpio_write(&g, 15, 0);
    CHECK(g.BSRR == 1u << 31);
    g.ODR = 1u << 5;
    gpio_toggle(&g, 5);
    CHECK(g.BSRR == 1u << 21);
    g.IDR = 1u << 4;
    CHECK(gpio_read(&g, 4) == 1 && gpio_read(&g, 3) == 0);
}
static void uart_baud(void)
{
    uart_regs_t r = {0};
    uart_t u;
    uart_init(&u, &r, 16000000, 115200);
    CHECK(r.BRR == 139); /* 138.9 */
    CHECK(r.CR1 == 0x202Cu);
}
static void uart_order(void)
{
    uart_regs_t r = {0};
    uart_t u;
    uart_init(&u, &r, 16000000, 115200);
    r.SR = 1u << 5;
    u.head = u.tail = 0xFFFFFFFEu; /* the counters wrap during this test */
    for (int i = 0; i < 5; i++) {
        r.DR = (uint32_t)('a' + i);
        uart_irq(&u);
    }
    for (int i = 0; i < 5; i++)
        CHECK(uart_getc(&u) == 'a' + i);
    CHECK(uart_getc(&u) == -1);
}
static void uart_full(void)
{
    uart_regs_t r = {0};
    uart_t u;
    uart_init(&u, &r, 16000000, 115200);
    r.SR = 1u << 5;
    for (uint32_t i = 0; i < UART_RX_SIZE + 3; i++) {
        r.DR = i;
        uart_irq(&u);
    }
    CHECK(u.lost == 3);
    for (int i = 0; i < UART_RX_SIZE; i++)
        CHECK(uart_getc(&u) == i);
    CHECK(uart_getc(&u) == -1);
}
static void uart_overrun(void)
{
    uart_regs_t r = {0};
    uart_t u;
    uart_init(&u, &r, 16000000, 115200);
    r.SR = (1u << 5) | (1u << 3);
    r.DR = 'x';
    uart_irq(&u);
    CHECK(u.lost == 1 && uart_getc(&u) == 'x');
}
static void uart_timeout(void)
{
    uart_regs_t r = {0};
    uart_t u;
    uart_init(&u, &r, 16000000, 115200);
    CHECK(uart_puts(&u, "x") == DRV_TIMEOUT);
}
static void spi_setup(void)
{
    spi_regs_t s = {0};
    spi_init(&s, 2);
    CHECK(s.CR1 == 0x354u);
}
static void spi_timeout(void)
{
    spi_regs_t s = {0};
    uint8_t b = 0;
    CHECK(spi_transfer(&s, &b, &b, 1) == DRV_TIMEOUT); /* TXE never set */
    s.SR = 2;
    CHECK(spi_transfer(&s, &b, &b, 1) == DRV_TIMEOUT); /* RXNE never set */
    s.SR = 0x83;
    CHECK(spi_transfer(&s, &b, &b, 1) == DRV_TIMEOUT); /* BSY never cleared */
    s.SR = 3;
    CHECK(spi_transfer(&s, &b, &b, 1) == DRV_OK);
}
static void i2c_setup(void)
{
    i2c_regs_t i = {0};
    i2c_init(&i, 16000000);
    CHECK(i.CR2 == 16 && i.CCR == 80 && i.TRISE == 17 && i.CR1 == 1);
}
static void i2c_args(void)
{
    i2c_regs_t i = {0};
    uint8_t b;
    CHECK(i2c_read(&i, 0x80, &b, 1) == DRV_BAD_ARG);
    CHECK(i2c_read(&i, 0x40, &b, 0) == DRV_BAD_ARG);
    CHECK(i2c_write(&i, 0x40, NULL, 1) == DRV_BAD_ARG);
    CHECK(i.CR1 == 0);
}
static void i2c_nack(void)
{
    i2c_regs_t i = {0};
    uint8_t b = 0;
    i.SR1 = 1u << 10;
    CHECK(i2c_write(&i, 0x40, &b, 1) == DRV_NACK);
    CHECK(i.CR1 & (1u << 9));       /* stop sent */
    CHECK(!(i.SR1 & (1u << 10)));   /* flag cleared */
}
static void i2c_busy(void)
{
    i2c_regs_t i = {0};
    uint8_t b = 0;
    i.SR2 = 2;
    CHECK(i2c_write(&i, 0x40, &b, 1) == DRV_TIMEOUT);
    i.SR2 = 0;
    CHECK(i2c_read(&i, 0x40, &b, 1) == DRV_TIMEOUT);
    i.SR1 = 1u << 8;
    CHECK(i2c_write(&i, 0x40, &b, 1) == DRV_BUS_ERROR);
}
static void i2c_length(void)
{
    for (size_t len = 1; len <= 8; len++) {
        i2c_regs_t i = {0};
        uint8_t b[10];
        memset(b, 0xEE, sizeof b);
        i.SR1 = 0xC7; /* every step is ready at once: SB, ADDR, BTF, RXNE, TXE */
        i.DR = 0;
        CHECK(i2c_read(&i, 0x40, b, len) == DRV_OK);
        for (size_t k = 0; k < sizeof b; k++)
            CHECK(b[k] == (k < len ? 0x81 : 0xEE)); /* 0x81 is the address byte, still in DR */
        CHECK((i.CR1 & (1u << 9)) && !(i.CR1 & (1u << 10))); /* stop set, ACK off */
    }
}
static void timer_setup(void)
{
    tim_regs_t t = {0};
    timer_init_1ms(&t, 16000000);
    CHECK(t.PSC == 15 && t.ARR == 999 && t.DIER == 1 && t.CR1 == 1 && t.SR == 0);
}
static void timer_tick(void)
{
    tim_regs_t t = {0};
    timer_init_1ms(&t, 16000000);
    t.SR = 0;
    timer_irq(&t); /* other interrupt source: must not count */
    CHECK(millis() == 0);
    for (int i = 0; i < 3; i++) {
        t.SR = 1;
        timer_irq(&t);
    }
    CHECK(millis() == 3 && !(t.SR & 1));
    CHECK(elapsed(0, 3) && !elapsed(0, 4));
    CHECK(elapsed(0xFFFFFFFEu, 5) && !elapsed(0xFFFFFFFEu, 6)); /* over the wrap */
}
static void sensor_math(void)
{
    const uint8_t d[2] = {0x68, 0x3A};
    CHECK(si7021_crc(d, 2) == 0x7C); /* example from the SHT21 data sheet, same checksum */
    for (uint32_t raw = 0; raw < 65536; raw++) {
        double want = 17572.0 * raw / 65536.0 - 4685.0, diff = si7021_to_centi((uint16_t)raw) - want;
        if (diff > 0.51 || diff < -0.51) { CHECK(!"conversion"); break; }
    }
}

int main(void)
{
    RUN("GPIO-01", "Setting up a pin leaves the other pins alone", gpio_mode);
    RUN("GPIO-02", "Alternate function goes to the right register", gpio_af);
    RUN("GPIO-03", "Write, toggle and read a pin", gpio_set);
    RUN("UART-01", "Baud rate register for 115200 at 16 MHz", uart_baud);
    RUN("UART-02", "Received characters keep their order", uart_order);
    RUN("UART-03", "Full buffer: old characters stay, lost ones are counted", uart_full);
    RUN("UART-04", "Overrun is counted", uart_overrun);
    RUN("UART-05", "Sending gives up when the UART hangs", uart_timeout);
    RUN("SPI-01", "Control register for master, mode 0, 2 MHz", spi_setup);
    RUN("SPI-02", "Transfer gives up when a flag never comes", spi_timeout);
    RUN("I2C-01", "Timing registers for 100 kHz at 16 MHz", i2c_setup);
    RUN("I2C-02", "Wrong arguments are refused before the bus is used", i2c_args);
    RUN("I2C-03", "No answer: stop is sent and the flag is cleared", i2c_nack);
    RUN("I2C-04", "Busy bus, missing flag and bus error are reported", i2c_busy);
    RUN("I2C-05", "Reading 1 to 8 bytes writes exactly that many", i2c_length);
    RUN("TIM-01", "Registers for a 1 ms tick", timer_setup);
    RUN("TIM-02", "Tick counts, also when the counter wraps", timer_tick);
    RUN("SENS-01", "Checksum and temperature for all 65536 raw values", sensor_math);
    return failed != 0;
}
