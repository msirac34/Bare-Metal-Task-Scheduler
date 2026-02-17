/*
 * timer.c
 *
 *  Created on: 17 Şub 2026
 *      Author: M. Sirac
 */

#include "stm32f4xx.h"
#include "timer.h"

void Timer2_Init(void)
{

    /* Enable TIM2 clock */
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    /* Prescaler
       84 MHz / 84 = 1 MHz
       1 tick = 1 us
    */

    TIM2->PSC = 84 - 1;

    /* max period */
    TIM2->ARR = 0xFFFFFFFF;

    /* reset counter */
    TIM2->CNT = 0;

    /* start timer */
    TIM2->CR1 |= TIM_CR1_CEN;

}

uint32_t Timer2_GetUs(void)
{

    return TIM2->CNT;

}
