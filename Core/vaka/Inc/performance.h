/*
 * performance.h
 *
 *  Created on: 18 Şub 2026
 *      Author: M. Sirac
 */

#ifndef PERFORMANCE_H_
#define PERFORMANCE_H_

#include <stdint.h>

#include "config.h"

#if PERF_ENABLE

void Perf_LoopStart(void);

void Perf_LoopEnd(void);


#if PERF_TASK_ENABLE

void Perf_TaskStart(uint32_t task_id);

void Perf_TaskEnd(uint32_t task_id);

#endif


#endif


#endif /* PERFORMANCE_H_ */
