/*
 * config.h
 *
 *  Created on: 18 Şub 2026
 *      Author: M. Sirac
 */

#ifndef CONFIG_H_
#define CONFIG_H_

/* ============================================================
 * PERFORMANCE MEASUREMENT CONFIGURATION
 * ============================================================ */

/* Master switch */
#define PERF_ENABLE                1

/* Loop measurement */
#define PERF_LOOP_ENABLE          1

/* Task measurement */
#define PERF_TASK_ENABLE          1

/* Loop Buffer size */
#define PERF_LOOP_BUFFER_SIZE     1000

/* Task Buffer size */
#define PERF_TASK_BUFFER_SIZE     50

/* Scheduler period */
#define PERF_LOOP_PERIOD_US      5000


#endif /* CONFIG_H_ */
