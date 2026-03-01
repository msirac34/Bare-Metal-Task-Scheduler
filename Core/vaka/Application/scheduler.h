/**
 * @file scheduler.h
 * @brief Bare-metal cooperative task scheduler with periodic and event-driven tasks.
 *
 * This module provides a deterministic scheduler infrastructure without using an RTOS.
 * - Periodic tasks are executed at fixed periods (ms) without accumulating drift.
 * - Event tasks can be triggered from ISRs via a flag mechanism.
 * - Time comparisons are overflow-safe using signed subtraction.
 *
 * Timing source: GetTick() must return a monotonically increasing tick in milliseconds.
 *
 * @note The scheduler is hardware-independent. Only the time source function must be
 *       provided by the platform layer.
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#ifndef SCHEDULER_H_
#define SCHEDULER_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef void (*task_callback_t)(void);

/**
 * @brief Scheduler task descriptor.
 *
 * For periodic tasks:
 * - period_ms defines execution period
 * - next_run holds the next absolute release time (ms tick)
 *
 * For event tasks:
 * - is_event = 1
 * - event_flag is set by Scheduler_TriggerEvent() and consumed in Scheduler_Run()
 */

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


/**
 * @brief Initialize scheduler and register default periodic tasks.
 *
 * This function clears internal task list and adds the periodic tasks defined by the application.
 * Must be called once during startup before Scheduler_Run().
 */
void Scheduler_Init(void);

/**
 * @brief Add a periodic task to the scheduler.
 *
 * The task will be executed every @p period_ms milliseconds without accumulating drift.
 * Uses overflow-safe time comparison.
 *
 * @param cb        Task callback function (must not be NULL).
 * @param period_ms Task period in milliseconds.
 * @return Task ID (>=0) on success, -1 if task list is full.
 */
int Scheduler_AddTask(task_callback_t cb, uint32_t period_ms);

/**
 * @brief Add an event-driven task to the scheduler.
 *
 * Event tasks are not periodic. They run when triggered via Scheduler_TriggerEvent().
 *
 * @param cb Task callback function (must not be NULL).
 * @return Task ID (>=0) on success, -1 if task list is full.
 */
int Scheduler_AddEventTask(task_callback_t cb);

/**
 * @brief Trigger an event task.
 *
 * Sets an internal flag consumed by Scheduler_Run(). Intended to be safe for ISR usage.
 * Multiple triggers before execution are coalesced into a single run (level-triggered behavior).
 *
 * @param id Task ID returned by Scheduler_AddEventTask().
 *
 * @note Level-triggered flag: multiple triggers before execution are coalesced.
 * @warning Caller must provide a valid task id. No bounds checking is performed.
 */
void Scheduler_TriggerEvent(int id);

/**
 * @brief Run scheduler loop once.
 *
 * Checks all enabled tasks and executes callbacks whose release time has arrived (periodic),
 * or whose event flag is set (event tasks).
 *
 * @note Call this function repeatedly in the main loop (super-loop).
 */
void Scheduler_Run(void);

/**
 * @brief Get number of tasks currently registered.
 * @return Task count.
 */
uint32_t Scheduler_GetTaskCount(void);

#ifdef __cplusplus
}
#endif

#endif

