/**
 * @file iwdg.h
 * @brief Independent Watchdog (IWDG) driver.
 *
 * Provides init and refresh API for STM32F4 IWDG.
 *
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#ifndef IWDG_H_
#define IWDG_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize IWDG and start watchdog.
 *
 * @note Timeout depends on LSI frequency and selected prescaler/reload values.
 *       Call IWDG_Refresh() periodically before timeout expires.
 */
void IWDG_Init(void);

/**
 * @brief Refresh (kick) the watchdog counter.
 */
void IWDG_Refresh(void);

#ifdef __cplusplus
}
#endif

#endif /* IWDG_H_ */
