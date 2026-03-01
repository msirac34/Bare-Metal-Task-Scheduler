/**
 * @file performance.c
 * @brief Performance monitoring implementation (loop/task time, frame load/activity).
 *
 * Measurements:
 * - loop_time_us: total execution time of one Scheduler_Run() call (us).
 * - loop stats: avg/min/max over last N samples using ring buffer + running sum.
 * - loop_idle_us: accumulated time spent outside task callbacks within the loop (debug metric).
 *
 * Frame-based metrics (recommended for streaming/interrupt-heavy systems):
 * - cpu_load_percent: App Load (tasks only) over a fixed 200 Hz frame budget (PERF_FRAME_PERIOD_US),
 *   scaled by 10000 (100.00% = 10000). Computed from sum of task execution times.
 * - cpu_activity_percent: Activity over the same frame budget computed as (budget - frame_idle_us),
 *   scaled by 10000.
 * - frame_time_us: measured time between consecutive Perf_FrameMark() calls (debug/jitter).
 *
 * @note In continuous DMA streaming mode, true CPU idle (WFI) may not occur frequently.
 *       Therefore frame-based utilization/activity metrics are used instead of idle/total CPU load.
 *
 * @author M. Sirac
 * @date 18 Feb 2026
 */

#include "config.h"

#if PERF_ENABLE

#include "performance.h"
#include "timer.h"
#include "diagnostics.h"

/* ---------- LOOP STATS ---------- */
static uint32_t buffer[PERF_LOOP_BUFFER_SIZE];
static uint32_t index = 0;
static uint32_t count = 0;
static uint64_t sum = 0;
static uint32_t min_val = 0xFFFFFFFFU;
static uint32_t max_val = 0U;

/* ---------- LOOP TIMING ---------- */
static uint32_t loop_start_us;
static uint32_t idle_start_us;
static uint32_t idle_accum_us;
static uint16_t loop_time_us;

static uint32_t frame_idle_us = 0;
static uint32_t frame_start_us = 0;
static uint32_t frame_busy_us = 0;

/* ---------- TASK STATS ---------- */
#if PERF_TASK_ENABLE
static uint32_t task_buffer[PERF_TASK_COUNT][PERF_TASK_BUFFER_SIZE];
static uint32_t task_index[PERF_TASK_COUNT];
static uint32_t task_count[PERF_TASK_COUNT];
static uint64_t task_sum[PERF_TASK_COUNT];
static uint32_t task_min[PERF_TASK_COUNT];
static uint32_t task_max[PERF_TASK_COUNT];
static uint32_t task_start[PERF_TASK_COUNT];
#endif

void Perf_Init(void)
{
    index = 0;
    count = 0;
    sum = 0;
    min_val = 0xFFFFFFFFU;
    max_val = 0U;
    frame_idle_us = 0;
    frame_start_us = Timer2_GetUs();
    frame_busy_us = 0;

    for (uint32_t i = 0; i < PERF_LOOP_BUFFER_SIZE; i++)
        buffer[i] = 0;

#if PERF_TASK_ENABLE
    for (uint32_t t = 0; t < PERF_TASK_COUNT; t++)
    {
        task_index[t] = 0;
        task_count[t] = 0;
        task_sum[t] = 0;
        task_min[t] = 0xFFFFFFFFU;
        task_max[t] = 0U;
        task_start[t] = 0;

        for (uint32_t k = 0; k < PERF_TASK_BUFFER_SIZE; k++)
            task_buffer[t][k] = 0;
    }
#endif
}

void Perf_LoopStart(void)
{
    loop_start_us = Timer2_GetUs();
    idle_accum_us = 0U;
}

void Perf_IdleStart(void)
{
    idle_start_us = Timer2_GetUs();
}

void Perf_IdleEnd(void)
{
    uint32_t dt = Timer2_Elapsed(idle_start_us);
    idle_accum_us += dt;
    frame_idle_us += dt;
}

void Perf_FrameMark(void)
{
    Diagnostics_t* diag = Diagnostics_Get();

    /* Measured frame duration (debug/jitter) */
    uint32_t frame_total = Timer2_Elapsed(frame_start_us);
    frame_start_us = Timer2_GetUs();

    /* Clamp idle to budget */
    uint32_t idle = frame_idle_us;
    if (idle > PERF_FRAME_PERIOD_US) idle = PERF_FRAME_PERIOD_US;

    /* Clamp busy (tasks only) to budget */
    uint32_t busy = frame_busy_us;
    if (busy > PERF_FRAME_PERIOD_US) busy = PERF_FRAME_PERIOD_US;

    /* 1) App Load (tasks only) */
    diag->cpu_load_percent = (uint16_t)((busy * 10000U) / PERF_FRAME_PERIOD_US);

    /* 2) Activity (everything except measured idle window) */
    uint32_t active = PERF_FRAME_PERIOD_US - idle;
    diag->cpu_activity_percent = (uint16_t)((active * 10000U) / PERF_FRAME_PERIOD_US);

    /* Debug outputs */
    diag->frame_idle_us = (uint16_t)((idle > 0xFFFFU) ? 0xFFFFU : idle);
    diag->frame_time_us = (uint16_t)((frame_total > 0xFFFFU) ? 0xFFFFU : frame_total);

    /* Reset accumulators for next frame */
    frame_idle_us = 0;
    frame_busy_us = 0;
}

void Perf_LoopEnd(void)
{
    Diagnostics_t* diag = Diagnostics_Get();



    diag->loop_count++;

    /* Save idle time for transparency/debug */
    diag->loop_idle_us = (uint16_t)((idle_accum_us > 0xFFFFU) ? 0xFFFFU : idle_accum_us);

    /* ---------- RING BUFFER ---------- */
    uint32_t old = buffer[index];
    buffer[index] = loop_time_us;

    index++;
    if (index >= PERF_LOOP_BUFFER_SIZE)
        index = 0;

    if (count < PERF_LOOP_BUFFER_SIZE)
        count++;

    /* ---------- SUM ---------- */
    sum = sum - old + loop_time_us;

    /* ---------- MIN MAX ---------- */
#if PERF_LOOP_MINMAX_ENABLE
    /* N-sample min/max (may require recompute on overwrite) */
    if (loop_time_us < min_val) min_val = loop_time_us;
    if (loop_time_us > max_val) max_val = loop_time_us;

    if (old == min_val || old == max_val)
    {
        min_val = 0xFFFFFFFFU;
        max_val = 0U;

        for (uint32_t i = 0; i < count; i++)
        {
            uint32_t v = buffer[i];
            if (v < min_val) min_val = v;
            if (v > max_val) max_val = v;
        }
    }
#else
    /* Running min/max since boot (cheap, deterministic) */
    if (loop_time_us < min_val) min_val = loop_time_us;
    if (loop_time_us > max_val) max_val = loop_time_us;
#endif

    /* Total loop execution time (includes perf overhead) */
    loop_time_us = (uint16_t)Timer2_Elapsed(loop_start_us);

    /* ---------- SAVE ---------- */
    diag->loop_time_us = loop_time_us;
    diag->loop_time_avg_us = (uint16_t)(sum / count);
    diag->loop_time_min_us = (uint16_t)min_val;
    diag->loop_time_max_us = (uint16_t)max_val;
}

#if PERF_TASK_ENABLE
void Perf_TaskStart(uint32_t id)
{
    task_start[id] = Timer2_GetUs();
}

void Perf_TaskEnd(uint32_t id)
{
    Diagnostics_t* diag = Diagnostics_Get();

    uint32_t time = Timer2_Elapsed(task_start[id]);
    diag->task_run_count[id]++;

    uint32_t old = task_buffer[id][task_index[id]];
    task_buffer[id][task_index[id]] = time;

    task_index[id]++;
    if (task_index[id] >= PERF_TASK_BUFFER_SIZE)
        task_index[id] = 0;

    if (task_count[id] < PERF_TASK_BUFFER_SIZE)
        task_count[id]++;

    task_sum[id] = task_sum[id] - old + time;

#if PERF_TASK_MINMAX_ENABLE
    /* N-sample min/max (may require recompute on overwrite) */
    if (time < task_min[id]) task_min[id] = time;
    if (time > task_max[id]) task_max[id] = time;

    if (old == task_min[id] || old == task_max[id])
    {
        task_min[id] = 0xFFFFFFFFU;
        task_max[id] = 0U;

        for (uint32_t i = 0; i < task_count[id]; i++)
        {
            uint32_t v = task_buffer[id][i];
            if (v < task_min[id]) task_min[id] = v;
            if (v > task_max[id]) task_max[id] = v;
        }
    }
#else
    /* Running min/max since boot (cheap, deterministic) */
    if (time < task_min[id]) task_min[id] = time;
    if (time > task_max[id]) task_max[id] = time;
#endif

    diag->task_time_avg_us[id] = (uint16_t)(task_sum[id] / task_count[id]);
    diag->task_time_max_us[id] = (uint16_t)task_max[id];
    frame_busy_us += time;
}
#endif /* PERF_TASK_ENABLE */

#endif /* PERF_ENABLE */
