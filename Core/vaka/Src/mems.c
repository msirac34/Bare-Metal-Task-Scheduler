/*
 * mems.c
 *
 *  Created on: 14 Şub 2026
 *      Author: M. Sirac
 */

#include "mems.h"
#include "spi_dma.h"
#include "diagnostics.h"
#include "gpio.h"

//Register Definitions for LIS302DL
#define LIS302DL_ADDR     (0x3B)
#define WHO_AM_I          (0x0F)
#define CTRL_REG1         (0x20)
#define CTRL_REG2         (0x21)
#define CTRL_REG3         (0x22)
#define HP_FILTER_RESET   (0x23)
#define STATUS_REG        (0x27)
#define OUT_X             (0x29)
#define OUT_Y             (0x2B)
#define OUT_Z             (0x2D)

// Calibration constants
#define X_OFFSET 18
#define THRESH_LOW -120
#define THRESH_HIGH 120

uint16_t length = 2;
uint8_t tx[2] = {0x8F,0x00};
uint8_t rx[2];
uint8_t hamsi = 1;

int16_t x_fin, y_fin, z_fin;


int16_t Convert_To_Val(uint16_t val){
	if ((val & 0x80) == 0x80){
		val = ~val;
		val += 1;
		val &= 0x00FF;
		val = ( val * 2300 ) / 127;
		return (-1 * val);
	}
	else
		return (( val * 2300 ) / 127);
}

void MEMS_Update(void)
{
	//Diagnostics_t* diag = Diagnostics_Get();

	// Use the Convert_To_Val function to convert raw data into actual data
	x_fin = Convert_To_Val(rx[1]) + X_OFFSET;
	y_fin = Convert_To_Val(rx[3]);
	z_fin = Convert_To_Val(rx[5]);
}

