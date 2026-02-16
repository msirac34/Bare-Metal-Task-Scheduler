/*
 * task.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "gpio.h"
#include "iwdg.h"
#include "temperature.h"
#include "acceleration.h"

void Task_1Hz(void)
{
	GPIO_LEDToggle(GPIO_LED_GREEN);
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

}

void Task_50Hz(void)
{
	IWDG_Refresh();
}

void Task_100Hz(void)
{
}

void Task_200Hz(void)
{
	Acceleration_Update();
}


