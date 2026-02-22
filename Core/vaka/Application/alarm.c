/*
 * alarm.c
 *
 *  Created on: 17 Şub 2026
 *      Author: M. Sirac
 */

#include "alarm.h"

#include <math.h>

#define LIS3DSH_SENSITIVITY   0.00006f   // 0.06 mg/LSB → g
#define GRAVITY_G             1.0f

// Alarm threshold
// 0.5g = 4.9 m/s²

#define ALARM_THRESHOLD_G     0.5f

static uint8_t alarm_active = 0;

void Alarm_Check(int16_t ax_filt, int16_t ay_filt, int16_t az_filt)
{

    // raw → g conversion

    float ax = ax_filt * LIS3DSH_SENSITIVITY;
    float ay = ay_filt * LIS3DSH_SENSITIVITY;
    float az = az_filt * LIS3DSH_SENSITIVITY;


    // total acceleration magnitude

    float magnitude = sqrtf(ax*ax + ay*ay + az*az);


    // remove gravity

    float dynamic_acc = fabsf(magnitude - GRAVITY_G);


    // check alarm

    if(dynamic_acc > ALARM_THRESHOLD_G)
    {
        alarm_active = 1;
    }

}


uint8_t Alarm_IsActive(void)
{
    return alarm_active;
}


void Alarm_Clear(void)
{
    alarm_active = 0;
}
