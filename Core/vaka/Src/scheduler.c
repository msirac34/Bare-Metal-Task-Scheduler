/*
 * scheduler.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "scheduler.h"
#include "task.h"
#include "systick.h"
#include "config.h"

#if PERF_ENABLE
#include "performance.h"
#endif


static uint32_t last_1Hz   = 0;
static uint32_t last_5Hz   = 0;
static uint32_t last_10Hz  = 0;
static uint32_t last_20Hz  = 0;
static uint32_t last_50Hz  = 0;
static uint32_t last_100Hz = 0;
static uint32_t last_200Hz = 0;
static uint32_t last_frame = 0;

void Scheduler_Run(void)
{
    uint32_t now = GetTick();

    if (now - last_frame >= 5)   // 5 ms frame
       {
           last_frame += 5;
		#if PERF_LOOP_ENABLE
           Perf_LoopStart();
		#endif

           if (now - last_1Hz >= 1000)
           {
               last_1Hz += 1000;

       #if PERF_TASK_ENABLE
               Perf_TaskStart(PERF_TASK_1HZ);
       #endif

               Task_1Hz();

       #if PERF_TASK_ENABLE
               Perf_TaskEnd(PERF_TASK_1HZ);
       #endif
           }


           if (now - last_5Hz >= 200)
           {
               last_5Hz += 200;

       #if PERF_TASK_ENABLE
               Perf_TaskStart(PERF_TASK_5HZ);
       #endif

               Task_5Hz();

       #if PERF_TASK_ENABLE
               Perf_TaskEnd(PERF_TASK_5HZ);
       #endif
           }


           if (now - last_10Hz >= 100)
           {
               last_10Hz += 100;

       #if PERF_TASK_ENABLE
               Perf_TaskStart(PERF_TASK_10HZ);
       #endif

               Task_10Hz();

       #if PERF_TASK_ENABLE
               Perf_TaskEnd(PERF_TASK_10HZ);
       #endif
           }


           if (now - last_20Hz >= 50)
           {
               last_20Hz += 50;

       #if PERF_TASK_ENABLE
               Perf_TaskStart(PERF_TASK_20HZ);
       #endif

               Task_20Hz();

       #if PERF_TASK_ENABLE
               Perf_TaskEnd(PERF_TASK_20HZ);
       #endif
           }


           if (now - last_50Hz >= 20)
           {
               last_50Hz += 20;

       #if PERF_TASK_ENABLE
               Perf_TaskStart(PERF_TASK_50HZ);
       #endif

               Task_50Hz();

       #if PERF_TASK_ENABLE
               Perf_TaskEnd(PERF_TASK_50HZ);
       #endif
           }


           if (now - last_100Hz >= 10)
           {
               last_100Hz += 10;

       #if PERF_TASK_ENABLE
               Perf_TaskStart(PERF_TASK_100HZ);
       #endif

               Task_100Hz();

       #if PERF_TASK_ENABLE
               Perf_TaskEnd(PERF_TASK_100HZ);
       #endif
           }


           if (now - last_200Hz >= 5)
           {

               last_200Hz += 5;

       #if PERF_TASK_ENABLE
               Perf_TaskStart(PERF_TASK_200HZ);
       #endif

               Task_200Hz();

       #if PERF_TASK_ENABLE
               Perf_TaskEnd(PERF_TASK_200HZ);
       #endif
           }
		#if PERF_LOOP_ENABLE
           Perf_LoopEnd();
		#endif
       }

}




