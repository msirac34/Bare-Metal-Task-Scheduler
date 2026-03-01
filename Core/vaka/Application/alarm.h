/**
 * @file alarm.h
 * @brief Dynamic acceleration alarm (latched).
 *
 * This module implements a simple shock / motion alarm based on the magnitude of
 * the 3-axis acceleration vector. The inputs are expected as filtered accelerometer
 * samples in sensor LSB units (int16_t). The module converts LSB to g internally.
 *
 * Alarm behavior:
 * - The alarm is latched: once triggered, it remains active until Alarm_Clear() is called.
 * - Threshold comparison is performed on the dynamic component:
 *     dynamic_acc = | |a| - 1g |
 *
 * Configuration constants are defined in alarm.c (can be moved to config.h if needed).
 *
 * @author M. Sirac
 * @date 17 Feb 2026
 */

#ifndef ALARM_H_
#define ALARM_H_

#ifdef __cplusplus
extern "C" {
#endif


#include <stdint.h>

/**
 * @brief Update alarm state using filtered accelerometer samples (LSB).
 *
 * This function computes the acceleration magnitude, removes the 1g gravity component,
 * and triggers the alarm if the configured threshold is exceeded.
 *
 * @param ax_filt Filtered acceleration on X axis in LSB.
 * @param ay_filt Filtered acceleration on Y axis in LSB.
 * @param az_filt Filtered acceleration on Z axis in LSB.
 *
 * @note The alarm is latched. When active, it will not automatically clear even if the
 *       acceleration returns below the threshold.
 */
void Alarm_Check(int16_t ax_filt, int16_t ay_filt, int16_t az_filt);

/**
 * @brief Query whether the alarm is active.
 *
 * @return 1 if alarm is active (latched), 0 otherwise.
 */
uint8_t Alarm_IsActive(void);

/**
 * @brief Clear (reset) the latched alarm state.
 */
void Alarm_Clear(void);

#ifdef __cplusplus
}
#endif

#endif /* ALARM_H_ */
