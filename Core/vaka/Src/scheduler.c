/*
 * scheduler.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "scheduler.h"
#include "task.h"
#include "systick.h"

static uint32_t last_1Hz   = 0;
static uint32_t last_5Hz   = 0;
static uint32_t last_10Hz  = 0;
static uint32_t last_20Hz  = 0;
static uint32_t last_50Hz  = 0;
static uint32_t last_100Hz = 0;
static uint32_t last_200Hz = 0;

void Scheduler_Run(void)
{
    uint32_t now = GetTick();

    if (now - last_1Hz >= 1000)
    {
        last_1Hz = now;
        Task_1Hz();
    }

    if (now - last_5Hz >= 200)
    {
        last_5Hz = now;
        Task_5Hz();
    }

    if (now - last_10Hz >= 100)
    {
        last_10Hz = now;
        Task_10Hz();
    }

    if (now - last_20Hz >= 50)
    {
        last_20Hz = now;
        Task_20Hz();
    }

    if (now - last_50Hz >= 20)
    {
        last_50Hz = now;
        Task_50Hz();
    }

    if (now - last_100Hz >= 10)
    {
        last_100Hz = now;
        Task_100Hz();
    }

    if (now - last_200Hz >= 5)
    {
        last_200Hz = now;
        Task_200Hz();
    }
}


