/**
 * @file task.h
 * @brief Application task callbacks executed by the bare-metal scheduler.
 *
 * This module contains all application-level tasks. The scheduler is only
 * responsible for timing and triggering; actual system behavior is implemented
 * here.
 *
 * Task frequencies:
 * - 1 Hz   : Reserved
 * - 5 Hz   : Reserved
 * - 10 Hz  : Temperature acquisition
 * - 20 Hz  : LED status management
 * - 50 Hz  : Watchdog refresh and communication service
 * - 100 Hz : Reserved
 * - 200 Hz : Acceleration acquisition
 *
 * Event tasks:
 * - ButtonEvent  : Clears alarm
 * - AsyncHandler : Handles asynchronous communication requests
 *
 * @note None of the task functions should block or wait (no busy-wait loops,
 *       no long delays). Tasks must complete quickly to preserve real-time behavior.
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#ifndef TASK_H_
#define TASK_H_

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 1 Hz periodic task (system housekeeping). */
void Task_1Hz(void);

/** @brief 5 Hz periodic task (reserved for future diagnostics). */
void Task_5Hz(void);

/** @brief 10 Hz periodic task (temperature sensor update). */
void Task_10Hz(void);

/** @brief 20 Hz periodic task (LED status control). */
void Task_20Hz(void);

/** @brief 50 Hz periodic task (watchdog refresh and communication service). */
void Task_50Hz(void);

/** @brief 100 Hz periodic task (reserved). */
void Task_100Hz(void);

/** @brief 200 Hz periodic task (acceleration acquisition). */
void Task_200Hz(void);

/**
 * @brief Button event task.
 *
 * Triggered when the user button interrupt occurs.
 * Clears active alarm conditions.
 *
 * @note Intended to be triggered via Scheduler_TriggerEvent() from ISR.
 */
void Task_ButtonEvent(void);

/**
 * @brief Asynchronous communication handler.
 *
 * Handles command-response style communication packets requested by the
 * ground station interface.
 */
void Task_AsyncHandler(void);

#ifdef __cplusplus
}
#endif

#endif
