/*
 * spi_dma.c
 *
 *  Created on: 12 Şub 2026
 *      Author: M. Sirac
 */
#include "spi_dma.h"

void SPI_Init(){
    // Enable SPI and DMA clock
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;

    // Select the Master Configuration
    SPI1->CR1 |= SPI_CR1_MSTR;

    SPI1->CR1 &= ~SPI_CR1_BIDIMODE;

    SPI1->CR1 &= ~SPI_CR1_RXONLY;

    // Set the Data Frame Format (DFF) to '0' or 8-bit.
    SPI1->CR1 &= ~SPI_CR1_DFF;

    // SSI and SSM bits in the SP1->CR1 register need to be set
    // to '1'
    SPI1->CR1 |= (SPI_CR1_SSI | SPI_CR1_SSM);

    // Setting Baud Rate
    SPI1->CR1 &= ~SPI_CR1_BR;

    // Set the transmission to MSB First Mode
    SPI1->CR1 &= ~SPI_CR1_LSBFIRST;

    // Configure CPOL and CPHASE to '0' and '0', respectively.
    // i.e. Clock is at '0' when idle, and data capture is done
    // on the first clock transition which is the rising edge.
    SPI1->CR1 &= ~SPI_CR1_CPHA;
    SPI1->CR1 &= ~SPI_CR1_CPOL;

    /* 10. Enable DMA for SPI */
    SPI1->CR2 |= SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN;

    // Enable SPI
    SPI1->CR1 |= SPI_CR1_SPE;



}

void SPI_DMA_RX_Config(uint8_t *rx_buffer, uint16_t length)
{
    DMA2_Stream2->CR &= ~DMA_SxCR_EN;
    while(DMA2_Stream2->CR & DMA_SxCR_EN);

    DMA2_Stream2->PAR  = (uint8_t)&SPI1->DR;
    DMA2_Stream2->M0AR = (uint8_t)rx_buffer;
    DMA2_Stream2->NDTR = length;

    // Channel 3
    DMA2_Stream2->CR &= ~DMA_SxCR_CHSEL;
    DMA2_Stream2->CR |= (3 << 25);

    DMA2_Stream2->CR |= DMA_SxCR_CIRC;

    // Peripheral to memory
    DMA2_Stream2->CR &= ~DMA_SxCR_DIR;

    DMA2_Stream2->CR |= DMA_SxCR_MINC;

    // 8-bit
    DMA2_Stream2->CR &= ~(DMA_SxCR_MSIZE | DMA_SxCR_PSIZE);

    DMA2_Stream2->CR |= DMA_SxCR_TCIE;

    NVIC_EnableIRQ(DMA2_Stream2_IRQn);

    DMA2_Stream2->CR |= DMA_SxCR_EN;
}

void SPI_DMA_TX_Config(uint8_t *tx_buffer, uint16_t length)
{
    DMA2_Stream3->CR &= ~DMA_SxCR_EN;
    while(DMA2_Stream3->CR & DMA_SxCR_EN);

    DMA2_Stream3->PAR  = (uint8_t)&SPI1->DR;
    DMA2_Stream3->M0AR = (uint8_t)tx_buffer;
    DMA2_Stream3->NDTR = length;

    DMA2_Stream3->CR &= ~DMA_SxCR_CHSEL;
    DMA2_Stream3->CR |= (3 << 25);

    // Memory to peripheral
    DMA2_Stream3->CR |= DMA_SxCR_DIR_0;

    DMA2_Stream3->CR |= DMA_SxCR_MINC;

    DMA2_Stream3->CR &= ~(DMA_SxCR_MSIZE | DMA_SxCR_PSIZE);

    DMA2_Stream3->CR |= DMA_SxCR_EN;
}

volatile uint8_t mems_data_ready = 0;

void DMA2_Stream2_IRQHandler(void)
{
    if(DMA2->LISR & DMA_LISR_TCIF2)
    {
        DMA2->LIFCR |= DMA_LIFCR_CTCIF2;
        mems_data_ready = 1;
    }
}
