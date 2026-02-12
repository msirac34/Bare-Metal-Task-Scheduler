/*
 * temperature.c
 *
 *  Created on: 12 Şub 2026
 *      Author: M. Sirac
 */

#include "temperature.h"
#include "adc_dma.h"
#include "stm32f4xx.h"
#include "diagnostics.h"
#include "systick.h"

#define ADC_MAX    	 	4095.0f
#define VREFINT			1.21f
#define VREFINT_CAL_V   3.3f

#define V25            0.76f
#define AVG_SLOPE      0.0025f

#define EMA_ALPHA           0.1f

static float temp_filtered = 0.0f;
static uint8_t temp_initialized = 0;

void Temperature_Update(void)
{
	Diagnostics_t* diag = Diagnostics_Get();

    uint16_t raw_temp  = ADC_GetTempRaw();
    uint16_t raw_vref  = ADC_GetVrefRaw();

    if(raw_vref == 0)
	{
    	diag->temp_valid = 0;
		return;
	}

    /* Gerçek Vref hesapla */
    float vref = (VREFINT * ADC_MAX) / raw_vref;

    /* ADC -> Volt */
    float vsense = (vref * raw_temp) / ADC_MAX;

    /* Volt -> °C */
    float temp = ((vsense - V25) / AVG_SLOPE) + 25.0f;

    if(!temp_initialized)
    {
        temp_filtered = temp;
        temp_initialized = 1;
    }
    else
    {
        temp_filtered = (EMA_ALPHA * temp) +
                        ((1.0f - EMA_ALPHA) * temp_filtered);
    }

    /* Diagnostics update */
    diag->temp_raw = temp;
    diag->temp_filtered = temp_filtered;
    diag->temp_last_update_ms = GetTick();
    diag->temp_valid = 1;

	if(temp_filtered < diag->temp_min)
		diag->temp_min = temp_filtered;

	if(temp_filtered > diag->temp_max)
		diag->temp_max = temp_filtered;
}
