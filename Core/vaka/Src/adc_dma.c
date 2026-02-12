/*
 * adc_dma.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "adc_dma.h"

#define ADC1EN			(1U<<8)
#define CR1_SCAN		(1U<<8)
#define CR2_DMA			(1U<<8)
#define CR2_DDS			(1U<<9)
#define CR2_CONT		(1U<<1)
#define CR2_ADCON		(1U<<0)
#define CR2_SWSTART		(1U<<30)

#define DMA2EN				(1U<<22)
#define DMA_SCR_EN  		(1U<<0)
#define DMA_SCR_MINC		(1U<<10)
#define DMA_SCR_PINC		(1U<<9)
#define DMA_SCR_CIRC		(1U<<8)
#define DMA_SCR_TCIE		(1U<<4)
#define DMA_SCR_TEIE		(1U<<2)
#define DMA_SFCR_DMDIS		(1U<<2)

#define ADC_CHANNEL_TEMP     16
#define ADC_CHANNEL_VREF     17


uint16_t adc_raw_data[NUM_OF_CHANNELS];

void ADC_Init(void)
{
	/************ADC Configuration**********/
	/*Enable clock access to ADC*/
	RCC->APB2ENR |= ADC1EN;

	/************ ENABLE TEMP SENSOR ************/
	ADC->CCR |= ADC_CCR_TSVREFE;

	/* Sample time for Channel 16 = 480 cycles */
	ADC1->SMPR1 |= (7U << 18);

	ADC1->SMPR1 |= (7U << 21);

	/*Set sequence length*/
	ADC1->SQR1 = (1U << 20);

	/*Set sequence*/
	ADC1->SQR3 = (ADC_CHANNEL_TEMP << 0) | (ADC_CHANNEL_VREF << 5);

	/*Enable scan mode*/
	ADC1->CR1 = CR1_SCAN;

	/*Select to use DMA*/
	ADC1->CR2 |=CR2_CONT |CR2_DMA|CR2_DDS;


	/************DMA Configuration**********/
	/*Enable clock access to DMA*/
	RCC->AHB1ENR |=DMA2EN;


	/*Disable DMA stream*/
	DMA2_Stream0->CR &=~DMA_SCR_EN;

	/*Wait till DMA is disabled*/
	while((DMA2_Stream0->CR & DMA_SCR_EN)){}

	/*Enable Circular mode*/
	DMA2_Stream0->CR |=DMA_SCR_CIRC;

	/*Set MSIZE i.e Memory data size to half-word*/

	DMA2_Stream0->CR |= (1U<<13);
	DMA2_Stream0->CR &= ~(1U<<14);

	/*Set PSIZE i.e Peripheral data size to half-word*/
	DMA2_Stream0->CR |= (1U<<11);
	DMA2_Stream0->CR &= ~(1U<<12);

	/*Enable memory addr increment*/
	DMA2_Stream0->CR |=DMA_SCR_MINC;

	/*Set periph address*/
	DMA2_Stream0->PAR = (uint32_t)(&(ADC1->DR));
	/*Set mem address*/
	DMA2_Stream0->M0AR = (uint32_t)(&adc_raw_data);

	/*Set number of transfer*/
	DMA2_Stream0->NDTR = (uint16_t)NUM_OF_CHANNELS;

	/*Enable DMA stream*/
	DMA2_Stream0->CR |= DMA_SCR_EN;

	/************ADC Configuration**********/
	/*Enable ADC*/
	ADC1->CR2 |=CR2_ADCON;

	/*Start ADC*/
	ADC1->CR2 |=CR2_SWSTART;
}

uint16_t ADC_GetTempRaw(void)
{
    uint32_t sum = 0;

    for(int i = 0; i < NUM_OF_CHANNELS; i += 2)
    {
        sum += adc_raw_data[i];   // çift index = TEMP
    }

    return (uint16_t)(sum / (NUM_OF_CHANNELS / 2));
}

uint16_t ADC_GetVrefRaw(void)
{
    uint32_t sum = 0;

    for(int i = 1; i < NUM_OF_CHANNELS; i += 2)
    {
        sum += adc_raw_data[i];   // çift index = TEMP
    }

    return (uint16_t)(sum / (NUM_OF_CHANNELS / 2));
}



