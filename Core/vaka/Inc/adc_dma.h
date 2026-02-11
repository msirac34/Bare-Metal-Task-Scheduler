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

void adc_dma_init(void);
#define NUM_OF_CHANNELS		2

#endif /* ADC_DMA_H_ */
