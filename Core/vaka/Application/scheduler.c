/*
 * scheduler.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "scheduler.h"

#include "systick.h"
#include "diagnostics.h"
#include "task.h"

#if PERF_ENABLE
#include "performance.h"
#endif

#define TASK_1HZ_PERIOD 	1000
#define TASK_5HZ_PERIOD 	200
#define TASK_10HZ_PERIOD 	100
#define TASK_20HZ_PERIOD 	50
#define TASK_50HZ_PERIOD	20
#define TASK_100HZ_PERIOD 	10
#define TASK_200HZ_PERIOD 	5

static task_t tasks[MAX_TASKS];

static uint32_t task_count = 0;


void Scheduler_Init(void)
{

    task_count = 0;

    Scheduler_AddTask(Task_1Hz, TASK_1HZ_PERIOD);

    Scheduler_AddTask(Task_5Hz, TASK_5HZ_PERIOD);

    Scheduler_AddTask(Task_10Hz, TASK_10HZ_PERIOD);

    Scheduler_AddTask(Task_20Hz, TASK_20HZ_PERIOD);

    Scheduler_AddTask(Task_50Hz, TASK_50HZ_PERIOD);

    Scheduler_AddTask(Task_100Hz, TASK_100HZ_PERIOD);

    Scheduler_AddTask(Task_200Hz, TASK_200HZ_PERIOD);

}


uint32_t Scheduler_GetTaskCount(void)
{

    return task_count;

}


int Scheduler_AddTask(task_callback_t cb, uint32_t period_ms)
{

    if(task_count >= MAX_TASKS)
        return -1;


    tasks[task_count].callback = cb;

    tasks[task_count].period_ms = period_ms;

    tasks[task_count].last_run = 0;

    tasks[task_count].next_run = period_ms;

    tasks[task_count].enabled = 1;

    tasks[task_count].is_event = 0;

    tasks[task_count].deadline_miss = 0;


    return task_count++;

}


int Scheduler_AddEventTask(task_callback_t cb)
{

    if(task_count >= MAX_TASKS)
        return -1;


    tasks[task_count].callback = cb;

    tasks[task_count].enabled = 1;

    tasks[task_count].is_event = 1;

    tasks[task_count].event_flag = 0;


    return task_count++;

}


void Scheduler_EnableTask(int id)
{

    tasks[id].enabled = 1;

}


void Scheduler_DisableTask(int id)
{

    tasks[id].enabled = 0;

}


void Scheduler_TriggerEvent(int id)
{

    tasks[id].event_flag = 1;

}



void Scheduler_Run(void)
{
    uint32_t now = GetTick();

#if PERF_ENABLE
    Perf_LoopStart();
#endif

    Diagnostics_UpdateUptime(now);

    for(uint32_t i = 0; i < task_count; i++)
    {
        if(!tasks[i].enabled)
            continue;

        if(!tasks[i].is_event)
        {
            if((int32_t)(now - tasks[i].next_run) >= 0)
            {
                uint32_t expected = tasks[i].next_run;
                uint32_t lateness = now - expected;

                if(lateness > 0)
                {
                    tasks[i].deadline_miss++;
                    Diagnostics_Get()->task_deadline_miss[i]++;
                }

                while((int32_t)(now - tasks[i].next_run) >= 0)
                {
                    tasks[i].next_run += tasks[i].period_ms;
                }

#if PERF_ENABLE && PERF_TASK_ENABLE
                Perf_TaskStart(i);
#endif

                tasks[i].callback();

#if PERF_ENABLE && PERF_TASK_ENABLE
                Perf_TaskEnd(i);
#endif
            }
        }
        else if(tasks[i].event_flag)
        {
            tasks[i].event_flag = 0;
#if PERF_ENABLE && PERF_TASK_ENABLE
                Perf_TaskStart(i);
#endif
            tasks[i].callback();
#if PERF_ENABLE && PERF_TASK_ENABLE
                Perf_TaskEnd(i);
#endif
        }
    }

#if PERF_ENABLE
    Perf_LoopEnd();
#endif
}






