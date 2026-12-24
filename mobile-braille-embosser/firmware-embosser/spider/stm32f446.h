/*
 * Only the STM32F446 registers this firmware uses, from ST's reference manual
 * RM0390. `make check-registers` compares them with ST's own header.
 */

#ifndef EMBOSS_STM32F446_H
#define EMBOSS_STM32F446_H

#include <stdint.h>

typedef volatile uint32_t reg32;

typedef struct gpio_regs {
    reg32 MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2];
} gpio_regs;

typedef struct timer_regs {
    reg32 CR1, CR2, SMCR, DIER, SR, EGR, CCMR1, CCMR2, CCER, CNT, PSC, ARR, RCR, CCR[4];
} timer_regs;

typedef struct usart_regs {
    reg32 SR, DR, BRR, CR1, CR2, CR3, GTPR;
} usart_regs;

typedef struct rcc_regs {
    reg32 CR, PLLCFGR, CFGR, CIR, AHB1RSTR, AHB2RSTR, AHB3RSTR, reserved0, APB1RSTR, APB2RSTR,
        reserved1[2], AHB1ENR, AHB2ENR, AHB3ENR, reserved2, APB1ENR, APB2ENR;
} rcc_regs;

typedef struct adc_regs {
    reg32 SR, CR1, CR2, SMPR1, SMPR2, JOFR[4], HTR, LTR, SQR1, SQR2, SQR3, JSQR, JDR[4], DR;
} adc_regs;

typedef struct watchdog_regs {
    reg32 KR, PR, RLR, SR;
} watchdog_regs;

#define GPIOA_BASE 0x40020000u
#define GPIOB_BASE 0x40020400u
#define GPIOC_BASE 0x40020800u
#define GPIOD_BASE 0x40020C00u
#define GPIOE_BASE 0x40021000u
#define TIM2_BASE 0x40000000u
#define TIM5_BASE 0x40000C00u
#define USART1_BASE 0x40011000u
#define ADC1_BASE 0x40012000u
#define ADC_CCR_ADDRESS 0x40012304u
#define RCC_BASE 0x40023800u
#define FLASH_ACR_ADDRESS 0x40023C00u
#define PWR_CR_ADDRESS 0x40007000u
#define IWDG_BASE 0x40003000u

#define TIM2_IRQ 28
#define USART1_IRQ 37
#define TIM5_IRQ 50

#define GPIOA ((gpio_regs *)GPIOA_BASE)
#define GPIOB ((gpio_regs *)GPIOB_BASE)
#define GPIOC ((gpio_regs *)GPIOC_BASE)
#define GPIOD ((gpio_regs *)GPIOD_BASE)
#define GPIOE ((gpio_regs *)GPIOE_BASE)
#define TIM2 ((timer_regs *)TIM2_BASE)
#define TIM5 ((timer_regs *)TIM5_BASE)
#define USART1 ((usart_regs *)USART1_BASE)
#define ADC1 ((adc_regs *)ADC1_BASE)
#define ADC_CCR (*(reg32 *)ADC_CCR_ADDRESS)
#define RCC ((rcc_regs *)RCC_BASE)
#define FLASH_ACR (*(reg32 *)FLASH_ACR_ADDRESS)
#define PWR_CR (*(reg32 *)PWR_CR_ADDRESS)
#define IWDG ((watchdog_regs *)IWDG_BASE)

/* The processor core, the same on every Cortex-M4. */
#define SYSTICK_CTRL (*(reg32 *)0xE000E010u)
#define NVIC_ISER ((reg32 *)0xE000E100u)
#define NVIC_ICER ((reg32 *)0xE000E180u)
#define NVIC_ICPR ((reg32 *)0xE000E280u)
#define NVIC_IPR ((volatile uint8_t *)0xE000E400u)
#define SCB_VTOR (*(reg32 *)0xE000ED08u)
#define SCB_CPACR (*(reg32 *)0xE000ED88u)

#endif /* EMBOSS_STM32F446_H */
