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

extern uint16_t adc_raw_data[NUM_OF_CHANNELS];

int main(void)
{
	GPIO_Init();
	Diagnostics_Init();
    SysTick_Init();
    IWDG_Init();
    adc_dma_init();
    while (1)
    {
        Scheduler_Run();
    }
}
