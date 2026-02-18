/*
 * performance.h
 *
 *  Created on: 18 Şub 2026
 *      Author: M. Sirac
 */

#ifndef PERFORMANCE_H_
#define PERFORMANCE_H_

#include <stdint.h>

typedef enum
{

    PERF_TASK_1HZ,
    PERF_TASK_5HZ,
    PERF_TASK_10HZ,
    PERF_TASK_20HZ,
    PERF_TASK_50HZ,
    PERF_TASK_100HZ,
    PERF_TASK_200HZ,

    PERF_TASK_COUNT

}PerfTaskId_t;


#include "config.h"

#if PERF_ENABLE

void Perf_Init(void);
void Perf_LoopStart(void);
void Perf_LoopEnd(void);

#if PERF_TASK_ENABLE

void Perf_TaskStart(PerfTaskId_t id);
void Perf_TaskEnd(PerfTaskId_t id);

#endif

#endif


#endif /* PERFORMANCE_H_ */
