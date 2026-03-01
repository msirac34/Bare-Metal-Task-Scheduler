/**
 * @file performance.h
 * @brief Loop/task execution time measurement and frame-based load/activity estimation.
 *
 * Provides lightweight instrumentation for a bare-metal scheduler:
 * - Loop execution time (us) for each Scheduler_Run() call.
 * - Loop statistics over last N samples: avg/min/max using ring buffer + running sum.
 * - Frame-based metrics at 200 Hz (PERF_FRAME_PERIOD_US):
 *   - cpu_load_percent: App Load (tasks only) scaled by 10000.
 *   - cpu_activity_percent: Activity (budget - measured idle window) scaled by 10000.
 *
 * Timing source:
 * - Requires a microsecond-resolution timer (Timer2_GetUs / Timer2_Elapsed).
 *
 * @author M. Sirac
 * @date 18 Feb 2026
 */

#ifndef PERFORMANCE_H_
#define PERFORMANCE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "config.h"

#if PERF_ENABLE

/** @brief Initialize internal buffers/statistics. Call once at startup. */
void Perf_Init(void);

/** @brief Mark start of one scheduler cycle measurement window. */
void Perf_LoopStart(void);

/** @brief Mark end of one scheduler cycle, update diagnostics/statistics. */
void Perf_LoopEnd(void);

/**
 * @brief Mark beginning of an idle section inside the current loop cycle.
 *
 * Call when the scheduler is not executing any task callback (application-idle window).
 */
void Perf_IdleStart(void);

/**
 * @brief Mark end of an idle section and accumulate idle time.
 *
 * Typically called right before executing a task callback, and again at loop end.
 */
void Perf_IdleEnd(void);

/**
 * @brief Mark 200 Hz frame boundary and update frame-based metrics.
 *
 * Updates diagnostics fields:
 * - cpu_load_percent (tasks-only utilization over PERF_FRAME_PERIOD_US)
 * - cpu_activity_percent (budget - measured idle window over PERF_FRAME_PERIOD_US)
 * - frame_time_us and frame_idle_us (debug/jitter visibility)
 *
 * @note Call from the 200 Hz task (preferably at the end of Task_200Hz) to finalize the frame.
 */
void Perf_FrameMark(void);

#if PERF_TASK_ENABLE
/** @brief Mark start time of task execution. */
void Perf_TaskStart(uint32_t task_id);

/** @brief Mark end time of task execution and update per-task stats. */
void Perf_TaskEnd(uint32_t task_id);
#endif /* PERF_TASK_ENABLE */

#endif /* PERF_ENABLE */

#ifdef __cplusplus
}
#endif

#endif /* PERFORMANCE_H_ */
