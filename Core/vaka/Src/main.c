/*
 * main.c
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
#include "adc_dma.h"
#include "spi_dma.h"
#include "lis3dsh.h"
#include "led.h"
#include "alarm.h"
#include "button.h"
#include "timer.h"
#include "performance.h"
#include "config.h"

int button_task_id;

static void FPU_Enable(void)
{
    SCB->CPACR |= (0xF << 20);   // CP10 ve CP11 full access
}

int main(void)
{
    SysTick_Init();
    Timer2_Init();
	FPU_Enable();
	Diagnostics_Init();
    ADC_Init();
    SPI_DMA_Init();
    LIS3DSH_Init();
    LED_Init();
    Button_Init();


    SPI_DMA_Start();

    Scheduler_Init();

    button_task_id = Scheduler_AddEventTask(Task_ButtonEvent);

    Scheduler_AddTask(Task_10Hz, 100);

    Scheduler_AddTask(Task_20Hz, 50);

    Scheduler_AddTask(Task_50Hz, 20);

    Scheduler_AddTask(Task_200Hz, 5);

    IWDG_Init();

    while (1)
    {

        Scheduler_Run();

    }
}

