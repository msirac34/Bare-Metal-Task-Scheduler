/*
 * lis3dsh.c
 *
 *  Created on: 16 Şub 2026
 *      Author: M. Sirac
 */

//--------------------------------
// CHIP SELECT PIN (PE3)
//--------------------------------

#include "lis3dsh.h"

#define CS_LOW()   GPIOE->BSRR |= GPIO_BSRR_BR3;
#define CS_HIGH()  GPIOE->BSRR |= GPIO_BSRR_BS3;

//--------------------------------
// DELAY
//--------------------------------

void delay(volatile uint32_t t)
{
    while(t--);
}

//--------------------------------
// SPI WRITE REGISTER
//--------------------------------

void SPI_Write(uint8_t reg, uint8_t data)
{

	CS_LOW();

	while(!(SPI1->SR & SPI_SR_TXE));
	SPI1->DR = reg;

	while(!(SPI1->SR & SPI_SR_RXNE));
	SPI1->DR;

	while(!(SPI1->SR & SPI_SR_TXE));
	SPI1->DR = data;

	while(!(SPI1->SR & SPI_SR_RXNE));
	SPI1->DR;

	CS_HIGH();

	delay(1000);
}

void LIS3DSH_Init()
{

// CTRL_REG4
// 100Hz, XYZ enable

SPI_Write(0x20,0x77);


// FIFO CTRL
// Stream mode

SPI_Write(0x2E,0x40);

}

