/*
 * adc_dma.h
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#ifndef ADC_DMA_H_
#define ADC_DMA_H_

#include <stdint.h>

void ADC_Init(void);
uint16_t ADC_GetTempRaw(void);
uint16_t ADC_GetVrefRaw(void);



#endif /* ADC_DMA_H_ */
