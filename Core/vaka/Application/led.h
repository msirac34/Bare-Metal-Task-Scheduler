/**
 * @file led.h
 * @brief LED PWM driver and LED visualization task interface.
 *
 * This module initializes TIM4 PWM outputs (PD12..PD15) and provides basic per-LED
 * brightness control. It also contains a periodic task that maps accelerometer
 * direction to LED brightness levels.
 *
 * Hardware mapping (STM32F4 Discovery-style):
 * - TIM4_CH1 -> PD12 (LED_RIGHT)
 * - TIM4_CH2 -> PD13 (LED_BOTTOM)
 * - TIM4_CH3 -> PD14 (LED_LEFT)
 * - TIM4_CH4 -> PD15 (LED_TOP)
 *
 * @author M. Sirac
 * @date 17 Feb 2026
 */

#ifndef LED_H_
#define LED_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief LED identifiers.
 *
 * The enum order is used by LED_SetBrightness() switch mapping.
 */
typedef enum
{
    LED_LEFT = 0,
    LED_RIGHT,
    LED_TOP,
    LED_BOTTOM
} LedId_t;

/**
 * @brief Initialize GPIO and TIM4 for PWM output.
 *
 * Configures PD12..PD15 as AF2 (TIM4) and enables PWM mode on TIM4 channels.
 *
 * @note This function assumes TIM4 clock and GPIO clocks follow the default STM32F4
 *       RCC configuration used in the project.
 */
void LED_Init(void);

/**
 * @brief Set LED brightness as a duty percentage.
 *
 * @param led LED identifier (see LedId_t).
 * @param duty Duty cycle percentage (expected range: 0..100).
 *
 * @note No clamping is performed in the current implementation; ensure duty is within
 *       0..100 to avoid exceeding the configured PWM range.
 */
void LED_SetBrightness(uint8_t led, uint8_t duty);

/**
 * @brief Periodic LED update task.
 *
 * Reads filtered accelerometer values from Diagnostics, checks alarm status, and sets
 * LED brightness levels to visualize orientation on the X-Y plane.
 *
 * Behavior:
 * - If alarm is active: all LEDs set to 100% and task returns.
 * - Otherwise: normalize (x,y,z) vector and map x/y sign & magnitude to LEDs.
 *
 * @note This task depends on Diagnostics and Alarm modules (application-level behavior).
 */
void LED_Task(void);

#ifdef __cplusplus
}
#endif

#endif /* LED_H_ */
