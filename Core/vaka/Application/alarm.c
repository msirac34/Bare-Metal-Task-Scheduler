/**
 * @file alarm.c
 * @brief Dynamic acceleration alarm (latched) implementation.
 *
 * The alarm converts filtered accelerometer samples (LSB) to g units using the sensor
 * sensitivity, computes the magnitude |a|, and compares the dynamic component:
 *
 *   dynamic_acc = | |a| - 1g |
 *
 * If dynamic_acc exceeds the configured threshold, the alarm becomes active and remains
 * active until cleared by Alarm_Clear().
 *
 * @author M. Sirac
 * @date 17 Feb 2026
 */

#include "alarm.h"
#include <math.h>

/** @name Alarm configuration
 *  @{
 */

/**
 * @brief LIS3DSH sensitivity in g/LSB.
 *
 * Typical value: 0.06 mg/LSB = 0.00006 g/LSB.
 * Adjust according to the selected full-scale setting and sensor datasheet.
 */
#define LIS3DSH_SENSITIVITY_G_PER_LSB  (0.00006f)

/** @brief Gravity magnitude in g (used to remove static 1g component). */
#define GRAVITY_G                     (1.0f)

/**
 * @brief Alarm threshold in g.
 *
 * Example: 0.5 g corresponds to approximately 4.9 m/s^2.
 */
#define ALARM_THRESHOLD_G             (0.5f)

/** @} */

/** @brief Latched alarm state (0 = inactive, 1 = active). */
static uint8_t alarm_active = 0U;

void Alarm_Check(int16_t ax_filt, int16_t ay_filt, int16_t az_filt)
{
    /* LSB -> g conversion */
    const float ax = (float)ax_filt * LIS3DSH_SENSITIVITY_G_PER_LSB;
    const float ay = (float)ay_filt * LIS3DSH_SENSITIVITY_G_PER_LSB;
    const float az = (float)az_filt * LIS3DSH_SENSITIVITY_G_PER_LSB;

    /* Total acceleration magnitude in g */
    const float magnitude = sqrtf((ax * ax) + (ay * ay) + (az * az));

    /* Dynamic acceleration by removing ~1g gravity component */
    const float dynamic_acc = fabsf(magnitude - GRAVITY_G);

    /* Latched trigger */
    if (dynamic_acc > ALARM_THRESHOLD_G)
    {
        alarm_active = 1U;
    }
}

uint8_t Alarm_IsActive(void)
{
    return alarm_active;
}

void Alarm_Clear(void)
{
    alarm_active = 0U;
}
