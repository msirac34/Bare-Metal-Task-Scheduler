/**
 * @file temperature.h
 * @brief Internal temperature estimation module.
 *
 * Uses ADC raw values from internal temperature sensor and Vrefint to estimate
 * temperature. Output is filtered with an exponential moving average (EMA) and
 * written to Diagnostics.
 *
 * @author M. Sirac
 * @date 12 Feb 2026
 */

#ifndef TEMPERATURE_H_
#define TEMPERATURE_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Read ADC values, compute temperature, filter it, and update diagnostics.
 */
void Temperature_Update(void);

#ifdef __cplusplus
}
#endif

#endif /* TEMPERATURE_H_ */
