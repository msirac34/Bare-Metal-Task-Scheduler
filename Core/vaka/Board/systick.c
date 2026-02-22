/*
 * systick.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "systick.h"

#define CTRL_ENABLE     (1U << 0)
#define CTRL_TICKINT    (1U << 1)
#define CTRL_CLCKSRC    (1U << 2)
#define CTRL_COUNTFLAG  (1U << 16)

/* By default, the frequency of the MCU is 168MHz */
#define ONE_MSEC_LOAD   168000

volatile uint32_t system_tick = 0;

void SysTick_Init(void)
{
    SysTick->LOAD = ONE_MSEC_LOAD - 1;
    SysTick->VAL  = 0;

    SysTick->CTRL = CTRL_CLCKSRC | CTRL_ENABLE | CTRL_TICKINT;
}

void SysTick_msDelay(uint32_t delay)
{
    SysTick->LOAD = ONE_MSEC_LOAD - 1;
    SysTick->VAL  = 0;

    SysTick->CTRL = CTRL_CLCKSRC;
    SysTick->CTRL |= CTRL_ENABLE;

    for (uint32_t i = 0; i < delay; i++)
    {
        while ((SysTick->CTRL & CTRL_COUNTFLAG) == 0) {}
    }

    SysTick->CTRL = 0;
}

void SysTick_Handler(void)
{
    system_tick++;
}

uint32_t GetTick(void)
{
    return system_tick;
}


