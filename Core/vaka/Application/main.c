/*
 * main.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */
#include <stdio.h>
#include <systick.h>
#include "system.h"
#include "timer.h"
#include "adc_dma.h"
#include "button.h"
#include "iwdg.h"
#include "lis3dsh.h"
#include "spi_dma.h"
#include "uart_dma.h"
#include "alarm.h"
#include "comm.h"
#include "config.h"
#include "diagnostics.h"
#include "led.h"
#include "performance.h"
#include "scheduler.h"
#include "task.h"

int main(void)
{
	Clock_Init();
    SysTick_Init();
    Timer2_Init();
	FPU_Enable();
	Diagnostics_Init();
    ADC_Init();
    SPI_DMA_Init();
    LIS3DSH_Init();
    LED_Init();
    UART_DMA_Init();

    UART_DMA_RX_Config();
    SPI_DMA_Start();

    Scheduler_Init();

    Button_Init();

    Comm_Init();

#if PERF_ENABLE
    Perf_Init();
#endif

    IWDG_Init();

    while (1)
    {
        Scheduler_Run();
    }
}

