/**
 * @file systick.c
 * @brief SysTick timebase driver implementation.
 *
 * Provides 1ms system tick based on SysTick interrupt.
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#include <systick.h>

#include "stm32f4xx.h"

#define CTRL_ENABLE     (1U << 0)
#define CTRL_TICKINT    (1U << 1)
#define CTRL_CLCKSRC    (1U << 2)
#define CTRL_COUNTFLAG  (1U << 16)

/**
 * @brief SysTick reload value for 1ms tick.
 *
 * @note This assumes CPU clock = 168 MHz and SysTick clock source = CPU clock.
 *       If CPU frequency changes, update this constant or compute from a config macro.
 */
#define ONE_MSEC_LOAD   168000U

/** @brief System millisecond tick counter (module-private). */
static volatile uint32_t system_tick = 0;

/**
 * @brief Initialize SysTick for 1ms tick interrupt.
 */
void SysTick_Init(void)
{
    SysTick->LOAD = ONE_MSEC_LOAD - 1U;
    SysTick->VAL  = 0U;

    SysTick->CTRL = CTRL_CLCKSRC | CTRL_ENABLE | CTRL_TICKINT;
}

/**
 * @brief SysTick interrupt handler.
 *
 * Increments the millisecond tick counter.
 *
 * @note Keep this ISR minimal to reduce jitter and interrupt latency.
 */
void SysTick_Handler(void)
{
    system_tick++;
}

/**
 * @brief Get system tick in milliseconds.
 */
uint32_t GetTick(void)
{
    return system_tick;
}

/**
 * @brief Blocking delay based on system tick.
 *
 * @warning Busy-wait implementation. Do not use inside periodic tasks.
 */
void SysTick_msDelay(uint32_t delay_ms)
{
    uint32_t start = GetTick();
    while ((uint32_t)(GetTick() - start) < delay_ms)
    {
        /* busy wait */
    }
}

