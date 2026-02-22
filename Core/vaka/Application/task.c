/*
 * task.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "task.h"

#include "acceleration.h"
#include "iwdg.h"
#include "alarm.h"
#include "comm.h"
#include "led.h"
#include "temperature.h"


void Task_1Hz(void)
{

}

void Task_5Hz(void)
{
}

void Task_10Hz(void)
{
	Temperature_Update();
}

void Task_20Hz(void)
{
	LED_Task();
}

void Task_50Hz(void)
{
	IWDG_Refresh();
	Comm_Task50Hz();
}

void Task_100Hz(void)
{

}

void Task_200Hz(void)
{
	Acceleration_Update();
}

void Task_ButtonEvent(void)
{
    Alarm_Clear();
}

void Task_AsyncHandler(void)
{
	Comm_AsyncHandler();
}
