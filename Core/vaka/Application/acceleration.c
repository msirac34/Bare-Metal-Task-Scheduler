/*
 * acceleration.c
 *
 *  Created on: 16 Şub 2026
 *      Author: M. Sirac
 */


#include "acceleration.h"

#include "systick.h"
#include "spi_dma.h"
#include "alarm.h"
#include "config.h"
#include "diagnostics.h"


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


void Acceleration_Update(void)
{

    Diagnostics_t* diag = Diagnostics_Get();

    if(DMA_Data_Ready())
    {

        uint8_t* buffer = SPI_DMA_GetBuffer();

        accel_x = (int16_t)((buffer[0] << 8) | buffer[5]);
        accel_y = (int16_t)((buffer[2] << 8) | buffer[1]);
        accel_z = (int16_t)((buffer[4] << 8) | buffer[3]);


        /* RAW */
        diag->mems_raw_x = accel_x;
        diag->mems_raw_y = accel_y;
        diag->mems_raw_z = accel_z;


        /* FIRST INIT */
        if(initialized == 0)
        {
            for(int i=0;i<FILTER_SIZE;i++)
            {
                buffer_x[i] = accel_x;
                buffer_y[i] = accel_y;
                buffer_z[i] = accel_z;

                sum_x += accel_x;
                sum_y += accel_y;
                sum_z += accel_z;
            }

            initialized = 1;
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

        if(index >= FILTER_SIZE)
            index = 0;


        /* filtered result */
        diag->mems_filt_x = (float)sum_x / FILTER_SIZE;
        diag->mems_filt_y = (float)sum_y / FILTER_SIZE;
        diag->mems_filt_z = (float)sum_z / FILTER_SIZE;

        diag->mems_last_update_ms = GetTick();
        diag->mems_valid = 1;
        diag->mems_update_count++;
        if((accel_x == 0 && accel_y == 0 && accel_z == 0) || (accel_x == 0xFF && accel_y == 0xFF && accel_z == 0xFF))
        {
        	diag->mems_error_count++;
            diag->mems_valid = 0;
        }

        ClearFlag();

    }
    else
    {

        diag->mems_valid = 0;
        diag->mems_timeout_count++;
    }
}
