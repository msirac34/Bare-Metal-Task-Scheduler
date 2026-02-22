/*
 * adc_dma.h
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#ifndef ADC_DMA_H_
#define ADC_DMA_H_

#include <stdint.h>
#include "stm32f4xx.h"

void ADC_Init(void);
uint16_t ADC_GetTempRaw(void);
uint16_t ADC_GetVrefRaw(void);

#define NUM_OF_CHANNELS		8

#endif /* ADC_DMA_H_ */
