/**
 * @file timer.c
 * @brief TIM2 microsecond timebase helper implementation.
 *
 * Configures TIM2:
 * - PSC = 83  (assuming 84 MHz timer clock => 1 MHz tick)
 * - ARR = 0xFFFFFFFF (free-running 32-bit counter)
 *
 * @author M. Sirac
 * @date 17 Feb 2026
 */

#include "timer.h"
#include "stm32f4xx.h"

/** @name TIM2 timebase configuration
 *  @{
 */
#define TIM2_PSC_FOR_84MHZ_1MHZ   (84U - 1U)
#define TIM2_ARR_MAX              (0xFFFFFFFFU)
/** @} */

void Timer2_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    TIM2->CR1 = 0U; /* stop timer */

    TIM2->PSC = TIM2_PSC_FOR_84MHZ_1MHZ;
    TIM2->ARR = TIM2_ARR_MAX;
    TIM2->CNT = 0U;

    TIM2->EGR |= TIM_EGR_UG;     /* apply prescaler immediately */
    TIM2->CR1 |= TIM_CR1_CEN;    /* start */
}

uint32_t Timer2_GetUs(void)
{
    return TIM2->CNT;
}

uint32_t Timer2_Elapsed(uint32_t start)
{
    const uint32_t now = TIM2->CNT;

    return (now >= start)
           ? (now - start)
           : (TIM2_ARR_MAX - start + now + 1U);
}
