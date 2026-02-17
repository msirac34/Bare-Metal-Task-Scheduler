/*
 * diagnostics.h
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#ifndef DIAGNOSTICS_H_
#define DIAGNOSTICS_H_

#include <stdint.h>

/* Reset reason bitmask */
typedef enum
{
    DIAG_RESET_UNKNOWN      = 0x00,
    DIAG_RESET_POWER_ON     = 0x01,
    DIAG_RESET_PIN          = 0x02,
    DIAG_RESET_SOFTWARE     = 0x04,
    DIAG_RESET_IWDG         = 0x08,
    DIAG_RESET_WWDG         = 0x10,
    DIAG_RESET_BROWN_OUT    = 0x20

} DiagResetReason_t;

/* System diagnostic structure */
typedef struct
{
    /* System Core */
    uint32_t uptime_ms;
    uint32_t task_overrun_count;
    DiagResetReason_t reset_reason;

    /* === Temperature Diagnostics === */
    uint16_t temp_raw;
    float    temp_filtered;
    float    temp_min;
    float    temp_max;
    uint32_t temp_last_update_ms;
    uint8_t  temp_valid;

    /* === MEMS Diagnostics === */

    uint32_t mems_update_count;

    uint32_t mems_timeout_count;

    uint32_t mems_error_count;

    uint32_t mems_last_update_ms;

    uint8_t  mems_valid;

    int16_t mems_raw_x;
    int16_t mems_raw_y;
    int16_t mems_raw_z;

    int16_t mems_filt_x;
    int16_t mems_filt_y;
    int16_t mems_filt_z;

    /* CPU Load Diagnostics */

    uint32_t loop_count;

    uint32_t loop_time_us;
    uint32_t loop_time_min_us;
    uint32_t loop_time_max_us;
    uint32_t loop_time_avg_us;

    uint8_t cpu_load_percent;

} Diagnostics_t;

/* Public API */
void Diagnostics_Init(void);
void Diagnostics_UpdateUptime(uint32_t tick);
void Diagnostics_ReportTaskOverrun(void);

Diagnostics_t* Diagnostics_Get(void);
void Diagnostics_ClearResetReason(void);

#endif
