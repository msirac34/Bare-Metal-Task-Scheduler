/*
 * gpio.h
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#ifndef GPIO_H_
#define GPIO_H_

#include <stdbool.h>
#include "stm32f4xx.h"

/* ================= LED PIN DEFINITIONS ================= */
/* STM32F407 Discovery Board LEDs (GPIOD) */

#define GPIO_LED_GREEN     (1U << 12)   /* PD12 */
#define GPIO_LED_ORANGE    (1U << 13)   /* PD13 */
#define GPIO_LED_RED       (1U << 14)   /* PD14 */
#define GPIO_LED_BLUE      (1U << 15)   /* PD15 */

/* ================= FUNCTION PROTOTYPES ================= */

/* LED Control */
void GPIO_Init(void);
void GPIO_LEDOn(uint16_t led_pin);
void GPIO_LEDOff(uint16_t led_pin);
void GPIO_LEDToggle(uint16_t led_pin);

/* Button Control */
bool GPIO_ButtonGetState(void);

#endif
