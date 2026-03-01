/**
 * @file uart_dma.h
 * @brief UART2 DMA driver (TX/RX) for STM32F4.
 *
 * Provides DMA-based UART transmission and reception.
 * - RX is configured in circular mode and triggers a "RX complete" flag when buffer is full.
 * - TX uses DMA stream and triggers a "TX complete" flag on transfer complete interrupt.
 *
 * Design goal:
 * - ISRs remain lightweight (flag set + interrupt flag clear).
 * - Application polls flags in scheduled tasks (deterministic super-loop).
 *
 * @author M. Sirac
 * @date 19 Feb 2026
 */

#ifndef UART_DMA_H_
#define UART_DMA_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "config.h"

/**
 * @brief Initialize UART2 and DMA clocks, GPIO pins and basic UART settings.
 */
void UART_DMA_Init(void);

/**
 * @brief Configure UART RX DMA stream.
 *
 * RX is configured in circular mode. When the RX buffer is completely filled,
 * DMA transfer-complete interrupt sets an internal RX complete flag.
 */
void UART_DMA_RX_Config(void);

/**
 * @brief Configure and start UART TX DMA transfer.
 *
 * @param msg_to_snd Pointer to memory buffer to transmit.
 * @param msg_len    Number of bytes to transmit.
 */
void UART_DMA_TX_Config(uint32_t msg_to_snd, uint32_t msg_len);

/**
 * @brief Get pointer to UART RX buffer (read-only).
 * @return Pointer to internal RX buffer of size COMM_RX_BUFFER_SIZE.
 */
const uint8_t* UART_DMA_GetRxBuffer(void);

/**
 * @brief Check if a new RX buffer has been received (buffer full event).
 * @return 1 if RX complete flag is set, 0 otherwise.
 */
uint8_t UART_DMA_IsRxComplete(void);

/**
 * @brief Clear RX complete flag after processing received data.
 */
void UART_DMA_ClearRxComplete(void);

/**
 * @brief Check if TX DMA transfer is complete and UART is ready for next TX.
 * @return 1 if TX complete flag is set, 0 otherwise.
 */
uint8_t UART_DMA_IsTxComplete(void);

/**
 * @brief Clear TX complete flag (mark TX as busy) before starting a new transfer.
 */
void UART_DMA_ClearTxComplete(void);

#ifdef __cplusplus
}
#endif

#endif /* UART_DMA_H_ */
