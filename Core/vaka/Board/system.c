/**
 * @file system.c
 * @brief System-level initialization (FPU and system clock).
 *
 * Configures FPU access and sets SYSCLK to 168 MHz from HSE using PLL.
 *
 * @author M. Sirac
 * @date 20 Feb 2026
 */

#include "system.h"
#include "stm32f4xx.h"

/** @name FPU configuration
 *  @{
 */
#define SCB_CPACR_CP10_CP11_FULL_ACCESS   (0xFU << 20U)  /**< CP10 and CP11 full access mask */
/** @} */

/** @name Clock configuration constants (project-specific)
 *  @{
 */
#define HSE_READY_TIMEOUT_LOOP_GUARD      (0U) /* unused: placeholder if you later add timeout */

/* PLL parameters for 168 MHz SYSCLK from 8 MHz HSE */
#define PLL_M_VALUE                      (8U)
#define PLL_N_VALUE                      (336U)
#define PLL_P_BITS_DIV2                  (0U)   /* PLLP bits: 00 -> /2 */
#define PLL_Q_VALUE                      (7U)

/* Flash latency for 168 MHz: 5 wait states */
#define FLASH_LATENCY_168MHZ             (FLASH_ACR_LATENCY_5WS)
/** @} */

void FPU_Enable(void)
{
    /* Enable CP10 and CP11 full access */
    SCB->CPACR |= SCB_CPACR_CP10_CP11_FULL_ACCESS;
}

void Clock_Init(void)
{
    /* 1) Enable HSE */
    RCC->CR |= RCC_CR_HSEON;
    while ((RCC->CR & RCC_CR_HSERDY) == 0U) { }

    /* 2) Flash configuration */
    FLASH->ACR |= (FLASH_ACR_ICEN |
                   FLASH_ACR_DCEN |
                   FLASH_ACR_PRFTEN |
                   FLASH_LATENCY_168MHZ);

    /* 3) PLL configuration */
    RCC->PLLCFGR =
          (PLL_M_VALUE << RCC_PLLCFGR_PLLM_Pos) |
          (PLL_N_VALUE << RCC_PLLCFGR_PLLN_Pos) |
          (PLL_P_BITS_DIV2 << RCC_PLLCFGR_PLLP_Pos) |
          RCC_PLLCFGR_PLLSRC_HSE |
          (PLL_Q_VALUE << RCC_PLLCFGR_PLLQ_Pos);

    /* 4) Enable PLL */
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U) { }

    /* 5) Bus prescalers */
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1;   /* AHB  = SYSCLK /1  */
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV4;  /* APB1 = HCLK /4    */
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV2;  /* APB2 = HCLK /2    */

    /* 6) SYSCLK source = PLL */
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;

    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) { }
}
