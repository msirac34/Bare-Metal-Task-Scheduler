/*
 * alarm.h
 *
 *  Created on: 17 Şub 2026
 *      Author: M. Sirac
 */

#ifndef ALARM_H_
#define ALARM_H_

#include <stdint.h>

void Alarm_Check(int16_t ax, int16_t ay, int16_t az);

uint8_t Alarm_IsActive(void);

void Alarm_Clear(void);


#endif /* ALARM_H_ */
