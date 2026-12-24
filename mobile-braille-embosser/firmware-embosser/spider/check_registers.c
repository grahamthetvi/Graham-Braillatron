/* Compiled only by `make check-registers`. It fails if an address is wrong. */
#include "stm32f446.h"

#include <stddef.h>

enum {
    OUR_ADC_CCR = ADC_CCR_ADDRESS,
    OUR_FLASH_ACR = FLASH_ACR_ADDRESS,
    OUR_PWR_CR = PWR_CR_ADDRESS,
    OUR_IWDG = IWDG_BASE,
    OUR_RCC = RCC_BASE,
    OUR_ADC1 = ADC1_BASE,
    OUR_USART1 = USART1_BASE,
    OUR_TIM2 = TIM2_BASE,
    OUR_TIM5 = TIM5_BASE,
    OUR_GPIOA = GPIOA_BASE,
    OUR_GPIOB = GPIOB_BASE,
    OUR_GPIOC = GPIOC_BASE,
    OUR_GPIOD = GPIOD_BASE,
    OUR_GPIOE = GPIOE_BASE,
    OUR_TIM2_IRQ = TIM2_IRQ,
    OUR_TIM5_IRQ = TIM5_IRQ,
    OUR_USART1_IRQ = USART1_IRQ
};
#undef ADC_CCR
#undef FLASH_ACR
#undef PWR_CR
#undef IWDG
#undef RCC
#undef ADC1
#undef USART1
#undef TIM2
#undef TIM5
#undef GPIOA
#undef GPIOB
#undef GPIOC
#undef GPIOD
#undef GPIOE
#undef ADC1_BASE
#undef IWDG_BASE
#undef RCC_BASE
#undef USART1_BASE
#undef TIM2_BASE
#undef TIM5_BASE
#undef GPIOA_BASE
#undef GPIOB_BASE
#undef GPIOC_BASE
#undef GPIOD_BASE
#undef GPIOE_BASE

#include "stm32f446xx.h"

#define SAME(a, b) _Static_assert((unsigned long)(a) == (unsigned long)(b), #a)
#define PLACE(ours, our_field, theirs, their_field)                                              \
    _Static_assert(offsetof(ours, our_field) == offsetof(theirs, their_field), #theirs "." #their_field)

SAME(OUR_ADC_CCR, ADC123_COMMON_BASE + offsetof(ADC_Common_TypeDef, CCR));
SAME(OUR_FLASH_ACR, FLASH_R_BASE + offsetof(FLASH_TypeDef, ACR));
SAME(OUR_PWR_CR, PWR_BASE + offsetof(PWR_TypeDef, CR));
SAME(OUR_IWDG, IWDG_BASE);
SAME(OUR_RCC, RCC_BASE);
SAME(OUR_ADC1, ADC1_BASE);
SAME(OUR_USART1, USART1_BASE);
SAME(OUR_TIM2, TIM2_BASE);
SAME(OUR_TIM5, TIM5_BASE);
SAME(OUR_GPIOA, GPIOA_BASE);
SAME(OUR_GPIOB, GPIOB_BASE);
SAME(OUR_GPIOC, GPIOC_BASE);
SAME(OUR_GPIOD, GPIOD_BASE);
SAME(OUR_GPIOE, GPIOE_BASE);
SAME(OUR_TIM2_IRQ, TIM2_IRQn);
SAME(OUR_TIM5_IRQ, TIM5_IRQn);
SAME(OUR_USART1_IRQ, USART1_IRQn);

PLACE(gpio_regs, MODER, GPIO_TypeDef, MODER);
PLACE(gpio_regs, PUPDR, GPIO_TypeDef, PUPDR);
PLACE(gpio_regs, IDR, GPIO_TypeDef, IDR);
PLACE(gpio_regs, BSRR, GPIO_TypeDef, BSRR);
PLACE(gpio_regs, AFR, GPIO_TypeDef, AFR);
PLACE(timer_regs, CR1, TIM_TypeDef, CR1);
PLACE(timer_regs, DIER, TIM_TypeDef, DIER);
PLACE(timer_regs, SR, TIM_TypeDef, SR);
PLACE(timer_regs, EGR, TIM_TypeDef, EGR);
PLACE(timer_regs, CNT, TIM_TypeDef, CNT);
PLACE(timer_regs, PSC, TIM_TypeDef, PSC);
PLACE(timer_regs, ARR, TIM_TypeDef, ARR);
PLACE(timer_regs, CCR, TIM_TypeDef, CCR1);
PLACE(usart_regs, SR, USART_TypeDef, SR);
PLACE(usart_regs, DR, USART_TypeDef, DR);
PLACE(usart_regs, BRR, USART_TypeDef, BRR);
PLACE(usart_regs, CR1, USART_TypeDef, CR1);
PLACE(rcc_regs, CR, RCC_TypeDef, CR);
PLACE(rcc_regs, PLLCFGR, RCC_TypeDef, PLLCFGR);
PLACE(rcc_regs, CFGR, RCC_TypeDef, CFGR);
PLACE(rcc_regs, AHB1ENR, RCC_TypeDef, AHB1ENR);
PLACE(rcc_regs, APB1ENR, RCC_TypeDef, APB1ENR);
PLACE(rcc_regs, APB2ENR, RCC_TypeDef, APB2ENR);
PLACE(adc_regs, CR2, ADC_TypeDef, CR2);
PLACE(adc_regs, SMPR2, ADC_TypeDef, SMPR2);
PLACE(adc_regs, SQR3, ADC_TypeDef, SQR3);
PLACE(adc_regs, DR, ADC_TypeDef, DR);
PLACE(watchdog_regs, KR, IWDG_TypeDef, KR);
PLACE(watchdog_regs, PR, IWDG_TypeDef, PR);
PLACE(watchdog_regs, RLR, IWDG_TypeDef, RLR);

/* The bits board.c sets by number. */
SAME(1u << 0, RCC_AHB1ENR_GPIOAEN);
SAME(1u << 4, RCC_AHB1ENR_GPIOEEN);
SAME(1u << 0, RCC_APB1ENR_TIM2EN);
SAME(1u << 3, RCC_APB1ENR_TIM5EN);
SAME(1u << 28, RCC_APB1ENR_PWREN);
SAME(1u << 4, RCC_APB2ENR_USART1EN);
SAME(1u << 8, RCC_APB2ENR_ADC1EN);
SAME(1u << 0, RCC_CR_HSION);
SAME(1u << 1, RCC_CR_HSIRDY);
SAME(1u << 16, RCC_CR_HSEON);
SAME(1u << 17, RCC_CR_HSERDY);
SAME(1u << 24, RCC_CR_PLLON);
SAME(1u << 25, RCC_CR_PLLRDY);
SAME(1u << 22, RCC_PLLCFGR_PLLSRC_HSE);
SAME(6, RCC_PLLCFGR_PLLN_Pos);
SAME(24, RCC_PLLCFGR_PLLQ_Pos);
SAME(28, RCC_PLLCFGR_PLLR_Pos);
SAME(5u << 10, RCC_CFGR_PPRE1_DIV4);
SAME(4u << 13, RCC_CFGR_PPRE2_DIV2);
SAME(2u, RCC_CFGR_SW_PLL);
SAME(2u << 2, RCC_CFGR_SWS_PLL);
SAME(3u << 14, PWR_CR_VOS);
SAME(1u << 8, FLASH_ACR_PRFTEN);
SAME(1u << 9, FLASH_ACR_ICEN);
SAME(1u << 10, FLASH_ACR_DCEN);
SAME(1u << 13, USART_CR1_UE);
SAME(1u << 5, USART_CR1_RXNEIE);
SAME(1u << 3, USART_CR1_TE);
SAME(1u << 2, USART_CR1_RE);
SAME(1u << 5, USART_SR_RXNE);
SAME(1u << 7, USART_SR_TXE);
SAME(1u << 16, ADC_CCR_ADCPRE_0);
SAME(1u << 0, ADC_CR2_ADON);
SAME(1u << 1, ADC_CR2_CONT);
SAME(1u << 30, ADC_CR2_SWSTART);
SAME(7u << 3, ADC_SMPR2_SMP1);
SAME(1u << 1, TIM_SR_CC1IF);
SAME(1u << 4, TIM_SR_CC4IF);
SAME(1u << 1, TIM_EGR_CC1G);
SAME(1u << 1, TIM_DIER_CC1IE);

SAME(0xE000E010u, SysTick_BASE);
SAME(0xE000E100u, NVIC_BASE + offsetof(NVIC_Type, ISER));
SAME(0xE000E180u, NVIC_BASE + offsetof(NVIC_Type, ICER));
SAME(0xE000E280u, NVIC_BASE + offsetof(NVIC_Type, ICPR));
SAME(0xE000E400u, NVIC_BASE + offsetof(NVIC_Type, IP));
SAME(0xE000ED08u, SCB_BASE + offsetof(SCB_Type, VTOR));
SAME(0xE000ED88u, SCB_BASE + offsetof(SCB_Type, CPACR));
