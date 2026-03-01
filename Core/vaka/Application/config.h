/**
 * @file config.h
 * @brief Project-wide compile-time configuration macros.
 *
 * This file centralizes tunable parameters to avoid magic numbers in the codebase.
 * It includes scheduler sizing, performance instrumentation, and filter settings.
 *
 * @author M. Sirac
 * @date 18 Feb 2026
 */

#ifndef CONFIG_H_
#define CONFIG_H_

/* ============================================================
 * SCHEDULER CONFIGURATION
 * ============================================================ */

/** Maximum number of tasks (periodic + event) supported by the scheduler. */
#define MAX_TASKS                 16U

/* ============================================================
 * PERFORMANCE MEASUREMENT CONFIGURATION
 * ============================================================ */

/** Master switch for performance instrumentation. */
#define PERF_ENABLE               1U

/** Enable loop timing (Scheduler_Run cycle time and statistics). */
#define PERF_LOOP_ENABLE          1U

/** Enable per-task timing (task execution time measurement). */
#define PERF_TASK_ENABLE          1U

/** Enable N-sample min/max recomputation for loop statistics (higher overhead). */
#define PERF_LOOP_MINMAX_ENABLE   1U

/** Enable N-sample min/max recomputation for task statistics (higher overhead). */
#define PERF_TASK_MINMAX_ENABLE   1U

/** Loop ring buffer size (number of samples). */
#define PERF_LOOP_BUFFER_SIZE     2000U

/** Task ring buffer size per task (number of samples). */
#define PERF_TASK_BUFFER_SIZE     50U

/** Scheduler frame budget in microseconds (200 Hz => 5000 us). */
#define PERF_FRAME_PERIOD_US      5000U

/**
 * Number of tasks tracked in diagnostics/performance arrays.
 * Typically equals MAX_TASKS, but can be set smaller to reduce telemetry size.
 */
#define PERF_TASK_COUNT           MAX_TASKS

/* ============================================================
 * FILTER CONFIGURATION
 * ============================================================ */

/** Acceleration moving average filter window size. */
#define FILTER_SIZE               8U

/** Temperature exponential moving average alpha coefficient. */
#define EMA_ALPHA                 0.1f

/* ============================================================
 * ADC / DMA CONFIGURATION
 * ============================================================ */

/** Number of ADC channels sampled via DMA. */
#define NUM_OF_CHANNELS           8U

/** UART RX command buffer size (bytes). */
#define COMM_RX_BUFFER_SIZE       6U

/** UART TX buffer size (bytes). */
#define COMM_TX_BUFFER_SIZE       256U

/** Telemetry build buffer size (bytes). */
#define COMM_TLM_BUFFER_SIZE      256U

#endif /* CONFIG_H_ */
