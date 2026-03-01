/**
 * @file adc_dma.c
 * @brief ADC1 + DMA2 Stream0 circular sampling driver.
 *
 * ADC sequence:
 *  1) Temperature sensor (ADC channel 16)
 *  2) Vrefint (ADC channel 17)
 *
 * DMA buffer layout (interleaved):
 *  [TEMP, VREF, TEMP, VREF, ...]
 *
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#include "adc_dma.h"
#include "config.h"
#include "stm32f4xx.h"

/* ADC channel numbers */
#define ADC_CHANNEL_TEMP     (16U)
#define ADC_CHANNEL_VREF     (17U)

/* DMA buffer: NUM_OF_CHANNELS samples (must be even) */
static volatile uint16_t adc_raw_data[NUM_OF_CHANNELS];

void ADC_Init(void)
{
    /* Enable ADC1 clock */
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    /* Enable temperature sensor and Vrefint channel */
    ADC->CCR |= ADC_CCR_TSVREFE;

    /**
     * Sample time: internal channels (TEMP, VREF) require long sample time.
     * Here: 480 cycles (SMPR1 for channels 10..18).
     */
    ADC1->SMPR1 |= (ADC_SMPR1_SMP16_0 | ADC_SMPR1_SMP16_1 | ADC_SMPR1_SMP16_2); /* ch16 = 480 */
    ADC1->SMPR1 |= (ADC_SMPR1_SMP17_0 | ADC_SMPR1_SMP17_1 | ADC_SMPR1_SMP17_2); /* ch17 = 480 */

    /* Sequence length: 2 conversions => L = 1 (because L stores N-1) */
    ADC1->SQR1 = (1U << ADC_SQR1_L_Pos);

    /* Sequence order: SQ1=temp(16), SQ2=vref(17) */
    ADC1->SQR3 = (ADC_CHANNEL_TEMP << ADC_SQR3_SQ1_Pos) |
                 (ADC_CHANNEL_VREF << ADC_SQR3_SQ2_Pos);

    /* Scan mode */
    ADC1->CR1 = ADC_CR1_SCAN;

    /* Continuous + DMA + DDS */
    ADC1->CR2 |= (ADC_CR2_CONT | ADC_CR2_DMA | ADC_CR2_DDS);

    /* Enable DMA2 clock */
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;

    /* Disable DMA stream 0 */
    DMA2_Stream0->CR &= ~DMA_SxCR_EN;
    while (DMA2_Stream0->CR & DMA_SxCR_EN) { }

    /* (Optional) Clear DMA flags for Stream0 if you use them elsewhere */
    /* DMA2->LIFCR = ... */

    /* Configure DMA2 Stream0:
     * - Peripheral-to-memory
     * - Circular
     * - MINC
     * - PSIZE=16-bit, MSIZE=16-bit
     */
    DMA2_Stream0->CR = 0U;
    DMA2_Stream0->CR |= DMA_SxCR_CIRC;
    DMA2_Stream0->CR |= DMA_SxCR_MINC;
    DMA2_Stream0->CR |= DMA_SxCR_MSIZE_0; /* 01: half-word */
    DMA2_Stream0->CR |= DMA_SxCR_PSIZE_0; /* 01: half-word */

    /* Addresses */
    DMA2_Stream0->PAR  = (uint32_t)&ADC1->DR;
    DMA2_Stream0->M0AR = (uint32_t)adc_raw_data;

    /* Number of transfers */
    DMA2_Stream0->NDTR = (uint16_t)NUM_OF_CHANNELS;

    /* Enable DMA stream */
    DMA2_Stream0->CR |= DMA_SxCR_EN;

    /* Enable ADC */
    ADC1->CR2 |= ADC_CR2_ADON;

    /* Start conversion */
    ADC1->CR2 |= ADC_CR2_SWSTART;
}

uint8_t ADC_DMA_IsActive(void)
{
    return (DMA2_Stream0->CR & DMA_SxCR_EN) ? 1U : 0U;
}

uint16_t ADC_GetTempRaw(void)
{
    uint32_t sum = 0U;

    /* TEMP samples at even indices: 0,2,4,... */
    for (int i = 0; i < NUM_OF_CHANNELS; i += 2)
    {
        sum += adc_raw_data[i];
    }

    return (uint16_t)(sum / (uint32_t)(NUM_OF_CHANNELS / 2));
}

uint16_t ADC_GetVrefRaw(void)
{
    uint32_t sum = 0U;

    /* VREF samples at odd indices: 1,3,5,... */
    for (int i = 1; i < NUM_OF_CHANNELS; i += 2)
    {
        sum += adc_raw_data[i];
    }

    return (uint16_t)(sum / (uint32_t)(NUM_OF_CHANNELS / 2));
}
