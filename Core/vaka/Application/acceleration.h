/**
 * @file acceleration.h
 * @brief MEMS accelerometer processing (raw parse + moving average filter).
 *
 * This module reads raw accelerometer samples (via SPI-DMA buffer),
 * applies a moving average filter, and updates Diagnostics fields.
 *
 * @author M. Sirac
 * @date 16 Feb 2026
 */

#ifndef ACCELERATION_H_
#define ACCELERATION_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief Polls MEMS data-ready flag, parses raw samples, filters them and updates diagnostics.
 *
 * Expected call rate: periodic (e.g., scheduler tick).
 * On successful update: mems_valid=1 and mems_last_update_ms updated.
 * On timeout: mems_valid=0 and timeout counter may increase (depending on implementation).
 */

void Acceleration_Update(void);

#ifdef __cplusplus
}
#endif

#endif /* ACCELERATION_H_ */
