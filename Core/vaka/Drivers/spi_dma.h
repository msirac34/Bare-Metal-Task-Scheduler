/**
 * @file spi_dma.h
 * @brief SPI1 + DMA2 circular MEMS readout driver.
 *
 * The driver performs circular SPI transfers using DMA:
 * - RX DMA writes incoming bytes to a fixed-size buffer.
 * - TX DMA continuously sends a command frame (e.g., read-out register address + dummy bytes).
 * - DMA RX Transfer Complete interrupt sets a data-ready flag.
 *
 * The application should poll SPI_DMA_IsDataReady(), read SPI_DMA_GetRxBuffer(),
 * then call SPI_DMA_ClearDataReady().
 *
 * @author M. Sirac
 * @date 12 Feb 2026
 */

#ifndef SPI_DMA_H_
#define SPI_DMA_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/** @brief Size of one MEMS SPI frame in bytes. */
#define SPI_DMA_FRAME_SIZE   (6U)

void SPI_DMA_Init(void);
void SPI_DMA_Start(void);

uint8_t SPI_DMA_IsDataReady(void);
void SPI_DMA_ClearDataReady(void);

/**
 * @brief Get pointer to latest RX buffer.
 * @return Pointer to a buffer of size SPI_DMA_FRAME_SIZE.
 */
const uint8_t* SPI_DMA_GetRxBuffer(void);

uint8_t SPI_DMA_IsBusy(void);

/**
 * @brief Return 1 if a DMA/SPI error was detected.
 *
 * @note Optional. If not used, it can always return 0.
 */
uint8_t SPI_DMA_HasError(void);

#ifdef __cplusplus
}
#endif

#endif /* SPI_DMA_H_ */
