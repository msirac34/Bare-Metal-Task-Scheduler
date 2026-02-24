/*
 * uart_dma.h
 *
 *  Created on: 19 Şub 2026
 *      Author: M. Sirac
 */

#ifndef UART_DMA_H_
#define UART_DMA_H_

#include <stdint.h>
#include "stm32f4xx.h"

#define UART_DATA_BUFF_SIZE		6

void UART_DMA_Init(void);
void UART_DMA_RX_Config(void);
void UART_DMA_TX_Config(uint32_t msg_to_snd, uint32_t msg_len);

#endif /* UART_DMA_H_ */
