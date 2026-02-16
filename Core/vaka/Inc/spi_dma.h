/*
 * spi_dma.h
 *
 *  Created on: 12 Şub 2026
 *      Author: M. Sirac
 */

#ifndef SPI_DMA_H_
#define SPI_DMA_H_

#include <stdint.h>
#include "stm32f4xx.h"

/* ============================
   Global Flags
   ============================ */

extern volatile uint8_t mems_data_ready;


/* ============================
   Function Prototypes
   ============================ */

/**
 * @brief SPI1 and DMA initialization
 */
void SPI_DMA_Init(void);


/**
 * @brief Start SPI DMA circular transfer
 */
void SPI_DMA_Start(void);


/**
 * @brief Check if new MEMS data is ready
 */
uint8_t DMA_Data_Ready(void);


/**
 * @brief Clear data ready flag
 */
void ClearFlag(void);


/**
 * @brief Get pointer to DMA RX buffer
 */
uint8_t* SPI_DMA_GetBuffer(void);


#endif /* SPI_DMA_H_ */
