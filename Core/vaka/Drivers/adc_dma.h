/**
 * @file adc_dma.h
 * @brief ADC1 + DMA2 Stream0 circular sampling for internal temperature sensor and Vrefint.
 *
 * This module configures:
 * - ADC1: scan mode, continuous conversion
 * - DMA2 Stream0: circular mode, memory increment
 *
 * The DMA buffer stores interleaved samples in the configured ADC sequence order:
 *   [TEMP, VREF, TEMP, VREF, ...]
 *
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#ifndef ADC_DMA_H_
#define ADC_DMA_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief Initialize ADC1 + DMA and start continuous conversion.
 *
 * @pre NUM_OF_CHANNELS must be even and >= 2.
 * @note ADC sequence order is TEMP then VREF. Buffer is interleaved accordingly.
 */
void ADC_Init(void);

/**
 * @brief Returns 1 if ADC DMA stream is enabled (running), else 0.
 */
uint8_t ADC_DMA_IsActive(void);

/**
 * @brief Get averaged raw temperature channel value (ADC counts).
 * @return Average of temperature samples (0..4095).
 */
uint16_t ADC_GetTempRaw(void);

/**
 * @brief Get averaged raw Vrefint channel value (ADC counts).
 * @return Average of Vrefint samples (0..4095).
 */
uint16_t ADC_GetVrefRaw(void);

#ifdef __cplusplus
}
#endif

#endif /* ADC_DMA_H_ */
