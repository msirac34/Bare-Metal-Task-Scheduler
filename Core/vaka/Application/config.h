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

#define MAX_TASKS 					16

/* Master switch */
#define PERF_ENABLE                1

/* Loop measurement */
#define PERF_LOOP_ENABLE          1

/* Task measurement */
#define PERF_TASK_ENABLE          1

/* Loop Buffer size */
#define PERF_LOOP_BUFFER_SIZE     2000

/* Task Buffer size */
#define PERF_TASK_BUFFER_SIZE     50

/* Scheduler period */
#define PERF_LOOP_PERIOD_US      5000

#define PERF_TASK_COUNT 		MAX_TASKS

//ACCELERATION FILTER

#define FILTER_SIZE 8

//TEMPERATURE FILTER

#define EMA_ALPHA           0.1f

//ADC DMA CHANNEL NUMBER

#define NUM_OF_CHANNELS		8




#endif /* CONFIG_H_ */
