/*
 * timer.h
 *
 *  Created on: 17 Şub 2026
 *      Author: M. Sirac
 */

#ifndef TIMER_H_
#define TIMER_H_

#include <stdint.h>
#include "stm32f4xx.h"
void Timer2_Init(void);

uint32_t Timer2_GetUs(void);

static inline uint32_t Timer2_Elapsed(uint32_t start)
{
    uint32_t now = TIM2->CNT;

    return (now >= start)
           ? (now - start)
           : (0xFFFFFFFF - start + now + 1);
}

#endif /* TIMER_H_ */
