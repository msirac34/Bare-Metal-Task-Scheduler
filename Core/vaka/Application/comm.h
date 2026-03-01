/**
 * @file comm.h
 * @brief Communication service (telemetry + command/response).
 *
 * Implements:
 * - Periodic telemetry transmission (called from a scheduler task).
 * - Reception of command packets from UART DMA RX buffer.
 * - CRC and header validation with diagnostics counters.
 * - Asynchronous responses triggered via scheduler event task (non-blocking).
 *
 * @author M. Sirac
 * @date 19 Feb 2026
 */

#ifndef COMM_H_
#define COMM_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/** @brief Initialize communication module and register async event task. */
void Comm_Init(void);

/** @brief 50 Hz communication service task (RX parse + telemetry send). */
void Comm_Task50Hz(void);

/** @brief Asynchronous handler for servicing requested command responses (event-driven). */
void Comm_AsyncHandler(void);

#ifdef __cplusplus
}
#endif

#endif /* COMM_H_ */
