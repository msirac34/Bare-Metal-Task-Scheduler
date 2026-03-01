/**
 * @file scheduler.c
 * @brief Bare-metal cooperative task scheduler (periodic + event-driven).
 *
 * This module implements a deterministic scheduler without using an RTOS.
 * Tasks are executed in the main loop (super-loop). Interrupts should remain
 * lightweight and may trigger event tasks via a flag mechanism.
 *
 * Key properties:
 * - Hardware-independent core logic (no direct peripheral/register access).
 * - Overflow-safe time comparison using signed subtraction.
 * - Drift-free periodic scheduling via absolute release times (next_run += period).
 * - Deadline miss monitoring reported to diagnostics.
 *
 * Time source:
 * - GetTick() must return a monotonically increasing millisecond tick counter.
 *   It is expected to be updated in an interrupt (e.g., SysTick handler).
 *
 * @note Scheduler callbacks must not block or execute long delays. Keep tasks short
 *       to preserve determinism and reduce jitter.
 *
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#include "systick.h"
#include "scheduler.h"

#include "diagnostics.h"
#include "task.h"

#if PERF_ENABLE
#include "performance.h"
#endif

/** @name Default periodic task periods (ms)
 *  @{
 */
#define TASK_1HZ_PERIOD     1000U
#define TASK_5HZ_PERIOD     200U
#define TASK_10HZ_PERIOD    100U
#define TASK_20HZ_PERIOD    50U
#define TASK_50HZ_PERIOD    20U
#define TASK_100HZ_PERIOD   10U
#define TASK_200HZ_PERIOD   5U
/** @} */

/**
 * @brief Internal task list (module-private).
 *
 * tasks[] holds both periodic and event tasks. The scheduler only uses fields
 * relevant to the task type (periodic vs event).
 */
static task_t tasks[MAX_TASKS];

/** @brief Number of tasks currently registered. */
static uint32_t task_count = 0;

/**
 * @brief Initialize scheduler and register default periodic tasks.
 *
 * Clears internal task list and registers the fixed-rate periodic tasks
 * defined by the application layer (task.c).
 */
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

/**
 * @brief Get number of currently registered tasks.
 * @return Task count.
 */
uint32_t Scheduler_GetTaskCount(void)
{
    return task_count;
}

/**
 * @brief Add a periodic task to the scheduler.
 *
 * The task is scheduled using an absolute release time approach:
 * - next_run is incremented by period_ms until it points to a future time.
 * This prevents drift accumulation even if the task runs late.
 *
 * Overflow safety:
 * - Time comparisons use (int32_t)(now - next_run) >= 0
 *
 * @param cb        Task callback function.
 * @param period_ms Period in milliseconds.
 * @return Task ID (>=0) on success, -1 if MAX_TASKS is reached.
 *
 * @note The scheduler does not check cb for NULL. Ensure a valid callback.
 */
int Scheduler_AddTask(task_callback_t cb, uint32_t period_ms)
{
    if (task_count >= MAX_TASKS)
        return -1;

    tasks[task_count].callback = cb;
    tasks[task_count].period_ms = period_ms;
    tasks[task_count].last_run = 0;
    tasks[task_count].next_run = period_ms;
    tasks[task_count].enabled = 1;
    tasks[task_count].is_event = 0;
    tasks[task_count].deadline_miss = 0;

    return (int)task_count++;
}

/**
 * @brief Add an event-driven task to the scheduler.
 *
 * Event tasks are executed when their flag is set via Scheduler_TriggerEvent().
 * They do not have a period.
 *
 * @param cb Task callback function.
 * @return Task ID (>=0) on success, -1 if MAX_TASKS is reached.
 *
 * @note The event mechanism is level-triggered (flag). Multiple triggers before
 *       execution are coalesced into a single run.
 */
int Scheduler_AddEventTask(task_callback_t cb)
{
    if (task_count >= MAX_TASKS)
        return -1;

    tasks[task_count].callback = cb;
    tasks[task_count].enabled = 1;
    tasks[task_count].is_event = 1;
    tasks[task_count].event_flag = 0;

    return (int)task_count++;
}

/**
 * @brief Enable a task by ID.
 * @param id Task ID returned from Scheduler_AddTask/AddEventTask().
 *
 * @warning No bounds checking is performed in this implementation. Ensure @p id
 *          is valid (0 <= id < Scheduler_GetTaskCount()).
 */
void Scheduler_EnableTask(int id)
{
    tasks[id].enabled = 1;
}

/**
 * @brief Disable a task by ID.
 * @param id Task ID returned from Scheduler_AddTask/AddEventTask().
 *
 * @warning No bounds checking is performed in this implementation. Ensure @p id
 *          is valid (0 <= id < Scheduler_GetTaskCount()).
 */
void Scheduler_DisableTask(int id)
{
    tasks[id].enabled = 0;
}

/**
 * @brief Trigger an event task by setting its flag.
 *
 * Intended usage:
 * - Called from an interrupt handler to defer work into the main loop.
 *
 * @param id Event task ID returned from Scheduler_AddEventTask().
 *
 * @warning No bounds/type checking is performed. Ensure @p id is valid and
 *          corresponds to an event task.
 * @note This is a flag-based trigger; repeated triggers before execution
 *       are coalesced into a single run.
 */
void Scheduler_TriggerEvent(int id)
{
    tasks[id].event_flag = 1;
}

/**
 * @brief Run one scheduler cycle (super-loop iteration).
 *
 * Scans all enabled tasks:
 * - Periodic tasks run when (now >= next_run) (overflow-safe).
 *   Deadline misses are counted and reported to diagnostics.
 * - Event tasks run when event_flag is set.
 *
 * Performance instrumentation (optional):
 * - Loop execution time and per-task time can be measured if PERF_ENABLE is on.
 *
 * @note Call this function continuously inside the main while(1) loop.
 */
void Scheduler_Run(void)
{
    uint32_t now = GetTick();

#if PERF_ENABLE
    Perf_LoopStart();
    Perf_IdleStart();
#endif

    for (uint32_t i = 0; i < task_count; i++)
    {
        if (!tasks[i].enabled)
            continue;

        if (!tasks[i].is_event)
        {
            if ((int32_t)(now - tasks[i].next_run) >= 0)
            {
                uint32_t expected = tasks[i].next_run;
                uint32_t lateness = now - expected;

                if (lateness > 0)
                {
                    tasks[i].deadline_miss++;
                    Diagnostics_Get()->task_deadline_miss[i]++;
                }

                while ((int32_t)(now - tasks[i].next_run) >= 0)
                {
                    tasks[i].next_run += tasks[i].period_ms;
                }
#if PERF_ENABLE
                Perf_IdleEnd();
#endif

#if PERF_ENABLE && PERF_TASK_ENABLE
                Perf_TaskStart(i);
#endif

                tasks[i].callback();

#if PERF_ENABLE && PERF_TASK_ENABLE
                Perf_TaskEnd(i);
#endif
#if PERF_ENABLE
                Perf_IdleStart();
#endif
            }
        }
        else if (tasks[i].event_flag)
        {
            tasks[i].event_flag = 0;

#if PERF_ENABLE
            Perf_IdleEnd();
#endif

#if PERF_ENABLE && PERF_TASK_ENABLE
            Perf_TaskStart(i);
#endif

            tasks[i].callback();

#if PERF_ENABLE && PERF_TASK_ENABLE
            Perf_TaskEnd(i);
#endif

#if PERF_ENABLE
            Perf_IdleStart();
#endif
        }
    }

#if PERF_ENABLE
    Perf_IdleEnd();
    Perf_LoopEnd();
#endif
}
