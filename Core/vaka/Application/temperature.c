/**
 * @file temperature.c
 * @brief Internal temperature estimation and filtering.
 *
 * Computes temperature from:
 * - ADC temperature sensor channel (Vsense)
 * - ADC Vrefint channel (to estimate actual Vref)
 *
 * Temperature equation (typical STM32 internal sensor model):
 *   Temp(C) = ((Vsense - V25) / AvgSlope) + 25
 *
 * Filter:
 * - Exponential moving average (EMA) using EMA_ALPHA (from config.h)
 *
 * Diagnostics:
 * - temp_filtered is stored as x100 (centi-degrees C) int16_t.
 *
 * @author M. Sirac
 * @date 12 Feb 2026
 */

#include "temperature.h"
#include "systick.h"

#include "config.h"
#include "diagnostics.h"
#include "adc_dma.h"

/* ADC constants */
#define ADC_MAX_COUNTS      (4095.0f)

/* STM32 internal reference voltage (typical) */
#define VREFINT_V           (1.21f)

/* STM32 internal temperature sensor calibration constants (typical) */
#define V25_V               (0.76f)
#define AVG_SLOPE_V_PER_C   (0.0025f)

/* Valid temperature window */
#define TEMP_MIN_C          (-40.0f)
#define TEMP_MAX_C          (125.0f)

/* Diagnostics scaling */
#define TEMP_SCALE_X100     (100.0f)

static float temp_filtered = 0.0f;
static uint8_t temp_initialized = 0U;
static uint8_t temp_minmax_initialized = 0U;

void Temperature_Update(void)
{
    Diagnostics_t* diag = Diagnostics_Get();

    const uint16_t raw_temp = ADC_GetTempRaw();
    const uint16_t raw_vref = ADC_GetVrefRaw();

    if (raw_vref == 0U)
    {
        diag->temp_valid = 0U;
        return;
    }

    /* Estimate actual Vref using Vrefint */
    const float vref = (VREFINT_V * ADC_MAX_COUNTS) / (float)raw_vref;

    /* Compute Vsense from raw_temp */
    const float vsense = (vref * (float)raw_temp) / ADC_MAX_COUNTS;

    /* Convert to temperature (°C) */
    const float temp_c = ((vsense - V25_V) / AVG_SLOPE_V_PER_C) + 25.0f;

    /* Sanity check */
    if ((temp_c < TEMP_MIN_C) || (temp_c > TEMP_MAX_C))
    {
        diag->temp_valid = 0U;
        return;
    }

    /* EMA filter */
    if (temp_initialized == 0U)
    {
        temp_filtered = temp_c;
        temp_initialized = 1U;
    }
    else
    {
        temp_filtered = (EMA_ALPHA * temp_c) + ((1.0f - EMA_ALPHA) * temp_filtered);
    }

    diag->temp_raw = raw_temp;

    /* Store as x100 (centi-degrees C) */
    const int16_t temp_x100 = (int16_t)(temp_filtered * TEMP_SCALE_X100);
    diag->temp_filtered = temp_x100;

    diag->temp_last_update_ms = GetTick();
    diag->temp_valid = 1U;

    /* Update min/max */
    if (temp_minmax_initialized == 0U)
    {
        diag->temp_min = temp_x100;
        diag->temp_max = temp_x100;
        temp_minmax_initialized = 1U;
    }
    else
    {
        if (temp_x100 < diag->temp_min) { diag->temp_min = temp_x100; }
        if (temp_x100 > diag->temp_max) { diag->temp_max = temp_x100; }
    }
}
