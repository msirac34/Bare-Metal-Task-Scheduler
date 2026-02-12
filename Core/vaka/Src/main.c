/*
 * task.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */
#include <stdio.h>
#include "systick.h"
#include "task.h"
#include "scheduler.h"
#include "iwdg.h"
#include "diagnostics.h"
#include "gpio.h"
#include "adc_dma.h"

static void FPU_Enable(void)
{
    SCB->CPACR |= (0xF << 20);   // CP10 ve CP11 full access
}

int main(void)
{
	FPU_Enable();
	GPIO_Init();
	Diagnostics_Init();
    SysTick_Init();
    IWDG_Init();
    ADC_Init();
    SPI_Init();

    while (1)
    {
        Scheduler_Run();
    }
}
