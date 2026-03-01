/**
 * @file systick.h
 * @brief SysTick timebase driver (1ms tick) for bare-metal scheduling.
 *
 * This module provides a millisecond tick counter updated in the SysTick interrupt.
 * It is typically used as the system timebase for cooperative schedulers.
 *
 * @note Keep the SysTick ISR lightweight to preserve determinism.
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#ifndef SYSTICK_H_
#define SYSTICK_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief Initialize SysTick to generate 1ms interrupts and update the system tick.
 *
 * This function configures SysTick LOAD/VAL/CTRL registers.
 * Time source must match the configured CPU clock.
 */
void SysTick_Init(void);

/**
 * @brief Get current system tick in milliseconds.
 *
 * @return Millisecond tick counter (wrap-around occurs naturally on uint32_t).
 */
uint32_t GetTick(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTICK_H_ */
