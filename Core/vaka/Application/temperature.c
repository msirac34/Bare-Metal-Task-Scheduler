/*
 * temperature.c
 *
 *  Created on: 12 Şub 2026
 *      Author: M. Sirac
 */

#include "temperature.h"

#include "stm32f4xx.h"
#include "config.h"
#include "diagnostics.h"
#include "systick.h"
#include "adc_dma.h"



#define ADC_MAX    	 	4095.0f
#define VREFINT			1.21f
#define VREFINT_CAL_V   3.3f

#define V25            	0.76f
#define AVG_SLOPE      	0.0025f
#define TEMP_MIN		-40
#define TEMP_MAX		125

static float temp_filtered = 0.0f;
static uint8_t temp_initialized = 0;

void Temperature_Update(void)
{
    Diagnostics_t* diag = Diagnostics_Get();

    uint16_t raw_temp = ADC_GetTempRaw();
    uint16_t raw_vref = ADC_GetVrefRaw();

    if(raw_vref == 0)
    {
        diag->temp_valid = 0;
        return;
    }

    float vref =
    (VREFINT * ADC_MAX)
    /
    raw_vref;

    float vsense =
    (vref * raw_temp)
    /
    ADC_MAX;

    float temp =
    ((vsense - V25)
    /
    AVG_SLOPE)
    +
    25.0f;


    if(temp < TEMP_MIN || temp > TEMP_MAX)
    {
        diag->temp_valid = 0;
        return;
    }


    if(!temp_initialized)
    {
        temp_filtered = temp;
        temp_initialized = 1;
    }
    else
    {
        temp_filtered =
        (EMA_ALPHA * temp)
        +
        ((1.0f - EMA_ALPHA) * temp_filtered);
    }


    diag->temp_raw = raw_temp;

    diag->temp_filtered = (int16_t)(temp_filtered * 100.0f);

    diag->temp_last_update_ms = GetTick();

    diag->temp_valid = 1;


    if(temp_filtered < diag->temp_min)
        diag->temp_min = (int16_t)(temp_filtered * 100.0f);

    if(temp_filtered > diag->temp_max)
        diag->temp_max = (int16_t)(temp_filtered * 100.0f);
}

