/*
 * scheduler.h
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#ifndef SCHEDULER_H_
#define SCHEDULER_H_

#include <stdint.h>

typedef void (*task_callback_t)(void);

typedef struct
{

    task_callback_t callback;

    uint32_t period_ms;

    uint32_t last_run;

    uint32_t next_run;

    uint8_t enabled;

    uint8_t is_event;

    volatile uint8_t event_flag;

    uint32_t deadline_miss;

} task_t;


void Scheduler_Init(void);

int Scheduler_AddTask(task_callback_t cb,
                      uint32_t period_ms);

int Scheduler_AddEventTask(task_callback_t cb);

void Scheduler_EnableTask(int id);

void Scheduler_DisableTask(int id);

void Scheduler_TriggerEvent(int id);

void Scheduler_Run(void);

uint32_t Scheduler_GetTaskCount(void);

#endif

