/*
 * led.h
 *
 *  Created on: 17 Şub 2026
 *      Author: M. Sirac
 */

#ifndef LED_H_
#define LED_H_

#include <stdint.h>

/* LED identifiers */
typedef enum
{
    LED_LEFT = 0,
    LED_RIGHT,
    LED_TOP,
    LED_BOTTOM

} LedId_t;


/* Public API */

void LED_Init(void);

void LED_SetBrightness(uint8_t led, uint8_t duty);

void LED_Task(void);

#endif /* LED_H_ */
