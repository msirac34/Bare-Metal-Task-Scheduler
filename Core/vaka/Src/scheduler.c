/*
 * scheduler.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "scheduler.h"
#include "task.h"
#include "systick.h"
#include "timer.h"
#include "diagnostics.h"

#define LOOP_PERIOD_US 5000

static uint32_t last_1Hz   = 0;
static uint32_t last_5Hz   = 0;
static uint32_t last_10Hz  = 0;
static uint32_t last_20Hz  = 0;
static uint32_t last_50Hz  = 0;
static uint32_t last_100Hz = 0;
static uint32_t last_200Hz = 0;

void Scheduler_Run(void)
{
	Diagnostics_t* diag = Diagnostics_Get();
    uint32_t now = GetTick();
    uint32_t start = Timer2_GetUs();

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

    /* loop time calculation */

    uint32_t end = Timer2_GetUs();

    uint32_t loop_time = end - start;


    diag->loop_time_us = loop_time;


    diag->loop_count++;


    /* min */

    if(loop_time < diag->loop_time_min_us)
    {

        diag->loop_time_min_us = loop_time;

    }


    /* max */

    if(loop_time > diag->loop_time_max_us)
    {

        diag->loop_time_max_us = loop_time;

    }


    /* avg */

    diag->loop_time_avg_us = ((diag->loop_time_avg_us * (diag->loop_count - 1)) + loop_time) / diag->loop_count;



    /* CPU load */

    if(loop_time < LOOP_PERIOD_US)
    {

        diag->cpu_load_percent = (loop_time * 100) / LOOP_PERIOD_US;

    }
    else
    {

        diag->cpu_load_percent = 100;

    }

}



