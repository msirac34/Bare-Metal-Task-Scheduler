/**
 * @file acceleration.c
 * @brief Accelerometer sample parsing and moving average filtering.
 *
 * Byte mapping in SPI DMA buffer must match MEMS register order.
 * Update the ACCEL_* byte index macros accordingly.
 *
 * @author M. Sirac
 * @date 16 Feb 2026
 */

#include "acceleration.h"
#include "systick.h"
#include "spi_dma.h"
#include "diagnostics.h"
#include "config.h"

/* raw values */
static int16_t accel_x;
static int16_t accel_y;
static int16_t accel_z;

/* ring buffers */
static int16_t buffer_x[FILTER_SIZE];
static int16_t buffer_y[FILTER_SIZE];
static int16_t buffer_z[FILTER_SIZE];

static int32_t sum_x = 0;
static int32_t sum_y = 0;
static int32_t sum_z = 0;

static uint8_t index = 0;
static uint8_t initialized = 0;

/** @name SPI DMA buffer byte indices (update to match sensor output order)
 *  @note Current mapping assumes a 1-byte shifted stream (XH,YL,YH,ZL,ZH,XL).
 *  @{
 */
#define ACCEL_X_H_IDX   (0U)
#define ACCEL_Y_L_IDX   (1U)
#define ACCEL_Y_H_IDX   (2U)
#define ACCEL_Z_L_IDX   (3U)
#define ACCEL_Z_H_IDX   (4U)
#define ACCEL_X_L_IDX   (5U)
/** @} */

/** @name Invalid sample patterns
 *  @{
 */
#define ACCEL_INVALID_ALL_ZERO  ((int16_t)0)
#define ACCEL_INVALID_ALL_FF    ((int16_t)-1)
/** @} */

static inline int16_t MakeS16(uint8_t lo, uint8_t hi)
{
    return (int16_t)((((uint16_t)hi) << 8) | (uint16_t)lo);
}

void Acceleration_Update(void)
{
    Diagnostics_t* diag = Diagnostics_Get();

    if (SPI_DMA_IsDataReady())
    {
        const uint8_t* buf = SPI_DMA_GetRxBuffer();

        /* parse raw (mapping via macros) */
        accel_x = MakeS16(buf[ACCEL_X_L_IDX], buf[ACCEL_X_H_IDX]);
        accel_y = MakeS16(buf[ACCEL_Y_L_IDX], buf[ACCEL_Y_H_IDX]);
        accel_z = MakeS16(buf[ACCEL_Z_L_IDX], buf[ACCEL_Z_H_IDX]);

        /* RAW */
        diag->mems_raw_x = accel_x;
        diag->mems_raw_y = accel_y;
        diag->mems_raw_z = accel_z;

        /* FIRST INIT */
        if (initialized == 0U)
        {
            for (int i = 0; i < FILTER_SIZE; i++)
            {
                buffer_x[i] = accel_x;
                buffer_y[i] = accel_y;
                buffer_z[i] = accel_z;

                sum_x += accel_x;
                sum_y += accel_y;
                sum_z += accel_z;
            }

            initialized = 1U;
        }
        else
        {
            /* remove oldest */
            sum_x -= buffer_x[index];
            sum_y -= buffer_y[index];
            sum_z -= buffer_z[index];

            /* add newest */
            buffer_x[index] = accel_x;
            buffer_y[index] = accel_y;
            buffer_z[index] = accel_z;

            sum_x += accel_x;
            sum_y += accel_y;
            sum_z += accel_z;
        }

        /* move index */
        index++;
        if (index >= FILTER_SIZE)
        {
            index = 0U;
        }

        /* filtered result */
        diag->mems_filt_x = (float)sum_x / (float)FILTER_SIZE;
        diag->mems_filt_y = (float)sum_y / (float)FILTER_SIZE;
        diag->mems_filt_z = (float)sum_z / (float)FILTER_SIZE;

        diag->mems_last_update_ms = GetTick();
        diag->mems_valid = 1U;
        diag->mems_update_count++;

        /* invalid pattern check */
        if (((accel_x == ACCEL_INVALID_ALL_ZERO) &&
             (accel_y == ACCEL_INVALID_ALL_ZERO) &&
             (accel_z == ACCEL_INVALID_ALL_ZERO)) ||
            ((accel_x == ACCEL_INVALID_ALL_FF) &&
             (accel_y == ACCEL_INVALID_ALL_FF) &&
             (accel_z == ACCEL_INVALID_ALL_FF)))
        {
            diag->mems_error_count++;
            diag->mems_valid = 0U;
        }

        SPI_DMA_ClearDataReady();
    }
    else
    {
        diag->mems_valid = 0U;
        diag->mems_timeout_count++;
    }
}
