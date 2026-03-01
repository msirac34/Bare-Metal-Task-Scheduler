/**
 * @file button.h
 * @brief External interrupt button driver (PA0 / EXTI0).
 *
 * Configures PA0 as input and routes it to EXTI0. On rising edge interrupt,
 * an event task is triggered via the scheduler.
 *
 * @author M. Sirac
 * @date 17 Feb 2026
 */

#ifndef BUTTON_H_
#define BUTTON_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize PA0 button interrupt and register event task.
 *
 * @note Debounce is not handled in this module unless explicitly added elsewhere.
 */
void Button_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* BUTTON_H_ */
