/*
 * performance.c
 *
 *  Created on: 18 Şub 2026
 *      Author: M. Sirac
 */

#include "config.h"

#if PERF_ENABLE

#include "performance.h"
#include "timer.h"
#include "diagnostics.h"


/* ---------- LOOP BUFFER ---------- */

static uint32_t buffer[PERF_LOOP_BUFFER_SIZE];

static uint32_t index = 0;
static uint32_t count = 0;

static uint64_t sum = 0;

static uint32_t min_val = 0xFFFFFFFF;
static uint32_t max_val = 0;


/* ---------- LOOP TIME ---------- */

static uint32_t loop_start;


/* ---------- TASK ---------- */

static uint32_t task_buffer[PERF_TASK_COUNT][PERF_TASK_BUFFER_SIZE];

static uint32_t task_index[PERF_TASK_COUNT];

static uint32_t task_count[PERF_TASK_COUNT];

static uint64_t task_sum[PERF_TASK_COUNT];

static uint32_t task_min[PERF_TASK_COUNT];

static uint32_t task_max[PERF_TASK_COUNT];

static uint32_t task_start[PERF_TASK_COUNT];



/* ================================================= */
/* INIT */
/* ================================================= */

void Perf_Init(void)
{

}


/* ================================================= */
/* LOOP START */
/* ================================================= */

void Perf_LoopStart(void)
{

    loop_start = Timer2_GetUs();

}


/* ================================================= */
/* LOOP END */
/* ================================================= */

void Perf_LoopEnd(void)
{

    Diagnostics_t* diag = Diagnostics_Get();

    uint32_t loop_time = Timer2_Elapsed(loop_start);


    /* loop counter */

    diag->loop_count++;


    /* CPU LOAD */

    if(loop_time < PERF_LOOP_PERIOD_US)
        diag->cpu_load_percent = (loop_time * 100) / PERF_LOOP_PERIOD_US;
    else
        diag->cpu_load_percent = 100;



    /* ---------- RING BUFFER ---------- */

    uint32_t old = buffer[index];

    buffer[index] = loop_time;

    index++;

    if(index >= PERF_LOOP_BUFFER_SIZE)
        index = 0;


    if(count < PERF_LOOP_BUFFER_SIZE)
        count++;



    /* ---------- SUM ---------- */

    sum = sum - old + loop_time;



    /* ---------- MIN MAX ---------- */

    if(loop_time < min_val)
        min_val = loop_time;

    if(loop_time > max_val)
        max_val = loop_time;


    /* recompute if overwritten */

    if(old == min_val || old == max_val)
    {

        min_val = 0xFFFFFFFF;
        max_val = 0;

        for(uint32_t i=0;i<count;i++)
        {

            uint32_t v = buffer[i];

            if(v < min_val) min_val = v;
            if(v > max_val) max_val = v;

        }

    }



    /* ---------- SAVE ---------- */

    diag->loop_time_us = loop_time;

    diag->loop_time_avg_us = sum / count;

    diag->loop_time_min_us = min_val;

    diag->loop_time_max_us = max_val;

}



/* ================================================= */
/* TASK START */
/* ================================================= */

void Perf_TaskStart(PerfTaskId_t id)
{

    task_start[id] = Timer2_GetUs();

}


/* ================================================= */
/* TASK END */
/* ================================================= */

void Perf_TaskEnd(PerfTaskId_t id)
{

    Diagnostics_t* diag = Diagnostics_Get();

    uint32_t time = Timer2_Elapsed(task_start[id]);



    uint32_t old = task_buffer[id][task_index[id]];



    task_buffer[id][task_index[id]] = time;



    task_index[id]++;

    if(task_index[id] >= PERF_TASK_BUFFER_SIZE)
        task_index[id] = 0;



    if(task_count[id] < PERF_TASK_BUFFER_SIZE)
        task_count[id]++;



    task_sum[id] = task_sum[id] - old + time;



    /* MIN MAX */

    if(time < task_min[id])
        task_min[id] = time;

    if(time > task_max[id])
        task_max[id] = time;



    if(old == task_min[id] || old == task_max[id])
    {

        task_min[id] = 0xFFFFFFFF;
        task_max[id] = 0;

        for(uint32_t i=0;i<task_count[id];i++)
        {

            uint32_t v = task_buffer[id][i];

            if(v < task_min[id])
                task_min[id] = v;

            if(v > task_max[id])
                task_max[id] = v;

        }

    }

    /* SAVE TO DIAGNOSTICS */

    diag->task_time_avg_us[id] =
        task_sum[id] / task_count[id];

    diag->task_time_max_us[id] =
        task_max[id];

}



#endif


