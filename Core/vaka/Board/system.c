/*
 * system.c
 *
 *  Created on: 20 Şub 2026
 *      Author: M. Sirac
 */

#include "system.h"

#include "stm32f4xx.h"

void FPU_Enable(void)
{
    SCB->CPACR |= (0xF << 20);   // CP10 ve CP11 full access
}
void Clock_Init(void)
{
    /* 1. HSE ON */
    RCC->CR |= RCC_CR_HSEON;
    while(!(RCC->CR & RCC_CR_HSERDY));

    /* 2. Flash wait states (168 MHz için 5 WS) */
    FLASH->ACR |= FLASH_ACR_ICEN |
                  FLASH_ACR_DCEN |
                  FLASH_ACR_PRFTEN |
                  FLASH_ACR_LATENCY_5WS;

    /* 3. PLL config
       HSE = 8 MHz
       PLLM = 8
       PLLN = 336
       PLLP = 2
       PLLQ = 7
    */
    RCC->PLLCFGR =
          (8 << 0)        |   // PLLM
          (336 << 6)      |   // PLLN
          (0 << 16)       |   // PLLP = 2
          (RCC_PLLCFGR_PLLSRC_HSE) |
          (7 << 24);          // PLLQ

    /* 4. PLL ON */
    RCC->CR |= RCC_CR_PLLON;
    while(!(RCC->CR & RCC_CR_PLLRDY));

    /* 5. Bus prescalers */
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1;   // AHB = 168
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV4;  // APB1 = 42
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV2;  // APB2 = 84

    /* 6. SYSCLK = PLL */
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;

    while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}
