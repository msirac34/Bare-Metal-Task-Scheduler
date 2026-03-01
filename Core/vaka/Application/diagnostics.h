/**
 * @file diagnostics.h
 * @brief System-wide diagnostics structure and API.
 *
 * Holds health/performance counters used for telemetry and debugging:
 * - Reset reason bitmask
 * - Uptime
 * - Sensor validity and min/max
 * - Loop performance stats (time/avg/min/max/count)
 * - CPU load (scaled percent)
 * - Optional per-task time stats and counters
 *
 * CPU load scaling (0..10000):
 * - cpu_load_percent: App Load (tasks only) scaled by 10000.
 * - cpu_activity_percent: Activity (everything except measured idle windows) scaled by 10000.
 *   0     => 0.00%
 *   10000 => 100.00%
 *
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#ifndef DIAGNOSTICS_H_
#define DIAGNOSTICS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "config.h"

/** @brief Reset reason bitmask. */
typedef enum
{
    DIAG_RESET_UNKNOWN      = 0x00, /**< Reset cause is unknown / not set. */
    DIAG_RESET_POWER_ON     = 0x01, /**< Power-on reset (POR). */
    DIAG_RESET_PIN          = 0x02, /**< External pin reset (NRST). */
    DIAG_RESET_SOFTWARE     = 0x04, /**< Software reset request. */
    DIAG_RESET_IWDG         = 0x08, /**< Independent watchdog reset. */
    DIAG_RESET_WWDG         = 0x10, /**< Window watchdog reset. */
    DIAG_RESET_BROWN_OUT    = 0x20  /**< Brown-out reset (BOR). */
} DiagResetReason_t;

/**
 * @brief System diagnostics structure reported via telemetry.
 *
 * This structure is updated by various modules (sensors, scheduler, comm, perf)
 * and exported to the host application through telemetry packets.
 */
typedef struct
{
    /* ================= System Core ================= */

    uint32_t uptime_ms;                 /**< System uptime in milliseconds (from GetTick). */
    DiagResetReason_t reset_reason;     /**< Reset reason bitmask (DiagResetReason_t). */

    /* ================= Temperature ================= */

    int16_t  temp_raw;                  /**< Latest raw temperature sample (ADC/sensor units). */
    int16_t  temp_filtered;             /**< Latest filtered temperature value. */
    int16_t  temp_min;                  /**< Minimum observed filtered temperature since boot/reset. */
    int16_t  temp_max;                  /**< Maximum observed filtered temperature since boot/reset. */
    uint32_t temp_last_update_ms;       /**< Timestamp of last temperature update (ms). */
    uint8_t  temp_valid;                /**< 1 if temperature data is valid/current, else 0. */

    /* ================= MEMS (Accelerometer) ================= */

    uint32_t mems_update_count;         /**< Number of successful MEMS updates. */
    uint32_t mems_timeout_count;        /**< Number of MEMS timeouts (no data / DMA timeout). */
    uint32_t mems_error_count;          /**< Number of MEMS errors (SPI/DMA/format errors). */
    uint32_t mems_last_update_ms;       /**< Timestamp of last MEMS update (ms). */
    uint8_t  mems_valid;                /**< 1 if MEMS data is valid/current, else 0. */

    int16_t mems_raw_x;                 /**< Latest raw X-axis accelerometer sample. */
    int16_t mems_raw_y;                 /**< Latest raw Y-axis accelerometer sample. */
    int16_t mems_raw_z;                 /**< Latest raw Z-axis accelerometer sample. */

    int16_t mems_filt_x;                /**< Latest filtered X-axis acceleration value. */
    int16_t mems_filt_y;                /**< Latest filtered Y-axis acceleration value. */
    int16_t mems_filt_z;                /**< Latest filtered Z-axis acceleration value. */

    /* ================= Scheduler Loop / Performance ================= */

    uint16_t loop_time_us;              /**< Last scheduler loop execution time (us). */
    uint16_t loop_time_avg_us;          /**< Average loop time over last N samples (us). */
    uint16_t loop_time_min_us;          /**< Minimum loop time over last N samples (us). */
    uint16_t loop_time_max_us;          /**< Maximum loop time over last N samples (us). */
    uint32_t loop_count;                /**< Number of scheduler loop iterations since boot. */

    uint16_t loop_idle_us;              /**< Accumulated "non-task" time within last scheduler loop (us). */

    uint16_t frame_idle_us;             /**< Accumulated "task-outside" time within last 200 Hz frame (us). */
    uint16_t frame_time_us;             /**< Measured duration between 200 Hz frame marks (us). */

    uint16_t cpu_load_percent;          /**< App Load (tasks only) scaled by 10000. */
    uint16_t cpu_activity_percent;      /**< Activity (everything except measured idle) scaled by 10000. */

    /* ================= Per-task Performance (optional) ================= */

    uint16_t task_time_max_us[PERF_TASK_COUNT]; /**< Maximum execution time per task (us). */
    uint16_t task_time_avg_us[PERF_TASK_COUNT]; /**< Average execution time per task (us). */

    uint32_t task_run_count[PERF_TASK_COUNT];   /**< Number of times each task has run. */
    uint32_t task_deadline_miss[PERF_TASK_COUNT]; /**< Deadline miss counters per task. */

    /* ================= Communication ================= */

    uint32_t tx_packet_count;           /**< Number of transmitted packets. */
    uint32_t rx_packet_count;           /**< Number of received packets. */
    uint32_t tx_byte_count;             /**< Number of transmitted bytes. */
    uint32_t rx_byte_count;             /**< Number of received bytes. */
    uint32_t header_error_count;        /**< Packet header/format error count. */
    uint32_t crc_error_count;           /**< Packet CRC error count. */

} Diagnostics_t;

/** @brief Initialize diagnostics fields and detect reset reason flags. */
void Diagnostics_Init(void);

/** @brief Update uptime using millisecond tick counter. */
void Diagnostics_UpdateUptime(uint32_t tick);

/** @brief Get pointer to global diagnostics instance. */
Diagnostics_t* Diagnostics_Get(void);

/** @brief Clear reset reason field after reporting. */
void Diagnostics_ClearResetReason(void);

#ifdef __cplusplus
}
#endif

#endif /* DIAGNOSTICS_H_ */
