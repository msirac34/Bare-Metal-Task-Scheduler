/**
 * @file diagnostics.c
 * @brief Diagnostics initialization and access API.
 *
 * Reads MCU reset flags and maintains a global Diagnostics_t structure.
 *
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#include "diagnostics.h"

#include "stm32f4xx.h"

#define DIAG_TEMP_MAX_INIT 32767
#define DIAG_TEMP_MIN_INIT -32767

#define DIAG_U16_MAX 0xFFFFU

static Diagnostics_t g_diagnostics;

void Diagnostics_Init(void)
{
    /* ================= RESET REASON ================= */

    g_diagnostics.reset_reason = DIAG_RESET_UNKNOWN;

    if (RCC->CSR & RCC_CSR_PORRSTF)
        g_diagnostics.reset_reason |= DIAG_RESET_POWER_ON;

    if (RCC->CSR & RCC_CSR_PINRSTF)
        g_diagnostics.reset_reason |= DIAG_RESET_PIN;

    if (RCC->CSR & RCC_CSR_SFTRSTF)
        g_diagnostics.reset_reason |= DIAG_RESET_SOFTWARE;

    if (RCC->CSR & RCC_CSR_IWDGRSTF)
        g_diagnostics.reset_reason |= DIAG_RESET_IWDG;

    if (RCC->CSR & RCC_CSR_WWDGRSTF)
        g_diagnostics.reset_reason |= DIAG_RESET_WWDG;

    if (RCC->CSR & RCC_CSR_BORRSTF)
        g_diagnostics.reset_reason |= DIAG_RESET_BROWN_OUT;

    RCC->CSR |= RCC_CSR_RMVF; /* Clear reset flags */


    /* ================= SYSTEM ================= */

    g_diagnostics.uptime_ms = 0;


    /* ================= TEMPERATURE ================= */

    g_diagnostics.temp_raw = 0;

    g_diagnostics.temp_filtered = 0;

    g_diagnostics.temp_min = DIAG_TEMP_MAX_INIT;

    g_diagnostics.temp_max = DIAG_TEMP_MIN_INIT;

    g_diagnostics.temp_last_update_ms = 0;

    g_diagnostics.temp_valid = 0;


    /* ================= MEMS ================= */

    g_diagnostics.mems_update_count = 0;

    g_diagnostics.mems_timeout_count = 0;

    g_diagnostics.mems_error_count = 0;

    g_diagnostics.mems_last_update_ms = 0;

    g_diagnostics.mems_valid = 0;

    g_diagnostics.mems_raw_x = 0;
    g_diagnostics.mems_raw_y = 0;
    g_diagnostics.mems_raw_z = 0;

    g_diagnostics.mems_filt_x = 0;
    g_diagnostics.mems_filt_y = 0;
    g_diagnostics.mems_filt_z = 0;


    /* ================= LOOP ================= */

    g_diagnostics.loop_time_us = 0;

    g_diagnostics.loop_time_avg_us = 0;

    g_diagnostics.loop_time_min_us = DIAG_U16_MAX;

    g_diagnostics.loop_time_max_us = 0;

    g_diagnostics.loop_count = 0;

    g_diagnostics.loop_idle_us = 0;

    g_diagnostics.frame_idle_us = 0;
    g_diagnostics.frame_time_us = 0;

    g_diagnostics.cpu_load_percent = 0;
    g_diagnostics.cpu_activity_percent = 0;


    /* ================= TASK ================= */

    for(int i = 0; i < PERF_TASK_COUNT; i++)
    {
        g_diagnostics.task_time_max_us[i] = 0;

        g_diagnostics.task_time_avg_us[i] = 0;

        g_diagnostics.task_run_count[i] = 0;

        g_diagnostics.task_deadline_miss[i] = 0;
    }


    /* ================= COMM ================= */

    g_diagnostics.tx_packet_count = 0;

    g_diagnostics.rx_packet_count = 0;

    g_diagnostics.tx_byte_count = 0;

    g_diagnostics.rx_byte_count = 0;

    g_diagnostics.header_error_count = 0;

    g_diagnostics.crc_error_count = 0;
}

void Diagnostics_UpdateUptime(uint32_t tick)
{
    g_diagnostics.uptime_ms = tick;
}

Diagnostics_t* Diagnostics_Get(void)
{
    return &g_diagnostics;
}

void Diagnostics_ClearResetReason(void)
{
    g_diagnostics.reset_reason = DIAG_RESET_UNKNOWN;
}
