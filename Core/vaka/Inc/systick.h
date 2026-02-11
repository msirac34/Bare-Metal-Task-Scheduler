/*
 * systick.h
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#ifndef SYSTICK_H_
#define SYSTICK_H_

#include <stdint.h>
#include "stm32f4xx.h"

void SysTick_Init(void);
void SysTick_msDelay(uint32_t delay);
uint32_t GetTick(void);

#endif /* SYSTICK_H_ */
