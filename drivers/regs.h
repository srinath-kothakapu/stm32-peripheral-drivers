/* Only the registers that the drivers need. Reference manual RM0390 (STM32F446). */
#ifndef REGS_H
#define REGS_H
#include <stdint.h>

typedef volatile uint32_t reg_t;

typedef struct { reg_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2]; } gpio_regs_t;
typedef struct { reg_t SR, DR, BRR, CR1, CR2, CR3, GTPR; } uart_regs_t;
typedef struct { reg_t CR1, CR2, SR, DR, CRCPR, RXCRCR, TXCRCR, I2SCFGR, I2SPR; } spi_regs_t;
typedef struct { reg_t CR1, CR2, OAR1, OAR2, DR, SR1, SR2, CCR, TRISE, FLTR; } i2c_regs_t;
typedef struct { reg_t CR1, CR2, SMCR, DIER, SR, EGR, CCMR1, CCMR2, CCER, CNT, PSC, ARR; } tim_regs_t;

#define GPIOA  ((gpio_regs_t *)0x40020000u)
#define GPIOB  ((gpio_regs_t *)0x40020400u)
#define USART2 ((uart_regs_t *)0x40004400u)
#define SPI1   ((spi_regs_t *)0x40013000u)
#define I2C1   ((i2c_regs_t *)0x40005400u)
#define TIM2   ((tim_regs_t *)0x40000000u)

#define RCC_AHB1ENR (*(reg_t *)0x40023830u)
#define RCC_APB1ENR (*(reg_t *)0x40023840u)
#define RCC_APB2ENR (*(reg_t *)0x40023844u)
#define NVIC_ISER   ((reg_t *)0xE000E100u)

#endif
