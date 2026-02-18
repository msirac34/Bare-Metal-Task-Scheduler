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
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    TIM2->CR1 = 0;          // stop timer

    TIM2->PSC = 16 - 1;     // prescaler
    TIM2->ARR = 0xFFFFFFFF;
    TIM2->CNT = 0;

    TIM2->EGR |= TIM_EGR_UG;  // <<< BU KRİTİK

    TIM2->CR1 |= TIM_CR1_CEN; // start
}

uint32_t Timer2_GetUs(void)
{

    return TIM2->CNT;

}
