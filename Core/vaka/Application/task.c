/**
 * @file task.c
 * @brief Application task implementations.
 *
 * Each function in this file is executed by the scheduler at a defined frequency
 * or triggered by an event. These tasks implement the high-level behavior of
 * the embedded system such as sensor acquisition, watchdog servicing, alarms
 * and communication handling.
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#include "task.h"


#include "config.h"
#include "acceleration.h"
#include "iwdg.h"
#include "alarm.h"
#include "comm.h"
#include "led.h"
#include "temperature.h"

#if PERF_ENABLE
#include "performance.h"
#endif

/**
 * @brief 1 Hz housekeeping task.
 *
 * Intended for low priority maintenance operations such as diagnostics,
 * uptime reporting, or slow monitoring tasks.
 */
void Task_1Hz(void)
{
}

/**
 * @brief 5 Hz diagnostics placeholder task.
 */
void Task_5Hz(void)
{
}

/**
 * @brief 10 Hz temperature acquisition.
 *
 * Updates temperature measurement from sensor and makes it available
 * to diagnostics and telemetry modules.
 */
void Task_10Hz(void)
{
    Temperature_Update();
}

/**
 * @brief 20 Hz LED status update.
 *
 * Drives status LED patterns representing system state.
 */
void Task_20Hz(void)
{
    LED_Task();
}

/**
 * @brief 50 Hz communication and watchdog service task.
 *
 * Responsibilities:
 * - Refresh independent watchdog to prevent system reset
 * - Service periodic communication tasks (telemetry, state updates)
 */
void Task_50Hz(void)
{
    IWDG_Refresh();
    Comm_Task50Hz();
}

/**
 * @brief 100 Hz reserved task.
 */
void Task_100Hz(void)
{
}

/**
 * @brief 200 Hz acceleration acquisition.
 *
 * Reads accelerometer data and updates filtered acceleration values.
 * This is a time-critical task and must execute quickly.
 */
void Task_200Hz(void)
{
    Acceleration_Update();
#if PERF_ENABLE
    Perf_FrameMark();
#endif
}

/**
 * @brief Button event handler.
 *
 * Executed when the user button interrupt triggers an event.
 * Clears alarm conditions.
 */
void Task_ButtonEvent(void)
{
    Alarm_Clear();
}

/**
 * @brief Asynchronous communication request handler.
 *
 * Processes command packets received from the ground station interface
 * and generates requested response packets.
 */
void Task_AsyncHandler(void)
{
    Comm_AsyncHandler();
}
