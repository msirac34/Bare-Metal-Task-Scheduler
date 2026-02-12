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

} Diagnostics_t;

/* Public API */
void Diagnostics_Init(void);
void Diagnostics_UpdateUptime(uint32_t tick);
void Diagnostics_ReportTaskOverrun(void);

Diagnostics_t* Diagnostics_Get(void);
void Diagnostics_ClearResetReason(void);

#endif
