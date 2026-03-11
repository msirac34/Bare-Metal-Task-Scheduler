/**
 * @file main.c
 * @brief System entry point and initialization sequence.
 *
 * This file contains the application startup flow:
 * - Clock and core services initialization
 * - Peripheral/driver initialization
 * - Scheduler initialization
 * - Super-loop execution (Scheduler_Run)
 *
 * The application is designed as a bare-metal super-loop with a cooperative scheduler.
 *
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#include <stdio.h>

#include "systick.h"
#include "system.h"
#include "timer.h"

#include "config.h"
#include "diagnostics.h"

#include "adc_dma.h"
#include "spi_dma.h"
#include "lis3dsh.h"
#include "uart_dma.h"
#include "button.h"
#include "iwdg.h"
#include "led.h"

#include "comm.h"
#include "scheduler.h"
#include "task.h"

#if PERF_ENABLE
#include "performance.h"
#endif

/**
 * @brief Application entry point.
 *
 * Initializes platform, drivers and services, then enters the super-loop.
 *
 * @return Not used (never returns).
 */
int main(void)
{
    /* ================= Platform / Core ================= */
    Clock_Init();
    FPU_Enable();
    SysTick_Init();
    Timer2_Init();

    /* ================= System Services ================= */
    Diagnostics_Init();

#if PERF_ENABLE
    Perf_Init();
#endif

    /* ================= Drivers / Peripherals ================= */
    ADC_Init();

    SPI_DMA_Init();
    LIS3DSH_Init();
    SPI_DMA_Start();

    LED_Init();

    UART_DMA_Init();
    UART_DMA_RX_Config();

    /* ================= Application Layer ================= */
    Scheduler_Init();
    Comm_Init();

    Button_Init();

    /* ================= Safety ================= */
    IWDG_Init();

    /* ================= Super-loop ================= */
    while (1)
    {
        Scheduler_Run();
    }
}
