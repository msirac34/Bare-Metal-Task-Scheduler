/*
 * iwdg.h
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */


#ifndef __IWDG_H__
#define __IWDG_H__

#include <stdint.h>
#include "stm32f4xx.h"


void IWDG_Init(void);
void IWDG_Refresh(void);

#endif
