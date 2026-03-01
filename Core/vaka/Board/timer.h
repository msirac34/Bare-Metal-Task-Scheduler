/**
 * @file timer.h
 * @brief TIM2 microsecond timebase helper.
 *
 * Initializes TIM2 as a free-running counter with 1 MHz tick (1 us).
 * Provides timestamp and elapsed-time computation with wrap-around handling.
 *
 * @author M. Sirac
 * @date 17 Feb 2026
 */

#ifndef TIMER_H_
#define TIMER_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize TIM2 as a 32-bit free-running counter at 1 MHz.
 *
 * @note Assumes TIM2 input clock is 84 MHz so PSC=83 results in 1 MHz counter tick.
 *       (Typical case when PCLK1=42 MHz and APB1 prescaler != 1 => TIM2CLK = 2*PCLK1.)
 */
void Timer2_Init(void);

/**
 * @brief Get current timebase counter in microseconds (wraps at 2^32).
 *
 * @return Current TIM2 counter value where 1 tick = 1 us.
 */
uint32_t Timer2_GetUs(void);

/**
 * @brief Compute elapsed microseconds since a start timestamp, handling wrap-around.
 *
 * @param start Start timestamp obtained from Timer2_GetUs().
 * @return Elapsed time in microseconds.
 */
uint32_t Timer2_Elapsed(uint32_t start);

#ifdef __cplusplus
}
#endif

#endif /* TIMER_H_ */
