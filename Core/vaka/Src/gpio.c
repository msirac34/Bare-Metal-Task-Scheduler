/*
 * gpio.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "gpio.h"

#define GPIOAEN			(1U<<0)
#define GPIOCEN			(1U<<2)
#define GPIODEN			(1U<<3)

#define LED_BS12		(1U<<12)  /*Bit Set Pin 12*/
#define LED_BR12		(1U<<28) /*Bit Reset Pin 12*/
#define BTN_PIN			(1U<<13)
#define LED_PIN			(1U<<12)

void led_init(void)
{
	/*Enable clock access to GPIOA*/
	RCC->AHB1ENR |= GPIODEN;

	/*Set PA5 mode to output mode*/
	GPIOD->MODER |=(1U<<24);
	GPIOD->MODER &=~(1U<<25);
}


void led_on(void)
{
	/*Set PA5 high*/
	GPIOD->BSRR |=LED_BS12;
}

void led_off(void)
{
	/*Set PA5 high*/
	GPIOD->BSRR |=LED_BR12;

}


void led_toggle(void)
{
	/*Toggle PA5*/
	GPIOD->ODR ^= LED_PIN;
}

void button_init(void)
{
	/*Enable clock access to PORTC*/
	RCC->AHB1ENR |=GPIOCEN;

	/*Set PC13 as an input pin*/
	GPIOC->MODER &=~(1U<<26);
	GPIOC->MODER &=~(1U<<27);

}


bool get_btn_state(void)
{

	/*Note : BTN is active low*/

	/*Check if button is pressed*/
	if(GPIOC->IDR & BTN_PIN)
	{
		return false;
	}
	else
	{
		return true;
	}

}
