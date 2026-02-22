/*
 * comm.h
 *
 *  Created on: 19 Şub 2026
 *      Author: M. Sirac
 */

#ifndef COMM_H_
#define COMM_H_


#include <stdint.h>

void Comm_Init(void);
void Comm_Task50Hz(void);
void Comm_AsyncHandler(void);


#endif /* COMM_H_ */
