/*
 * gpio.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "gpio.h"

/* Clock Enable Macros */
#define GPIOCEN    (1U << 2)
#define GPIODEN    (1U << 3)

/* ================= LED FUNCTIONS ================= */

void GPIO_Init(void)
{
    /* Enable clock access to GPIOD */
    RCC->AHB1ENR |= GPIODEN;
    /* Enable clock access to GPIOC */
    RCC->AHB1ENR |= GPIOCEN;

    /* Set PD12–PD15 as output mode (01) */
    GPIOD->MODER |=  (1U << 24);
    GPIOD->MODER &= ~(1U << 25);

    GPIOD->MODER |=  (1U << 26);
    GPIOD->MODER &= ~(1U << 27);

    GPIOD->MODER |=  (1U << 28);
    GPIOD->MODER &= ~(1U << 29);

    GPIOD->MODER |=  (1U << 30);
    GPIOD->MODER &= ~(1U << 31);

    /* Set PC13 as input (00) */
    GPIOC->MODER &= ~(1U << 26);
    GPIOC->MODER &= ~(1U << 27);
}

void GPIO_LEDOn(uint16_t led_pin)
{
    GPIOD->BSRR = led_pin;
}

void GPIO_LEDOff(uint16_t led_pin)
{
    GPIOD->BSRR = (led_pin << 16);
}

void GPIO_LEDToggle(uint16_t led_pin)
{
    GPIOD->ODR ^= led_pin;
}

/* ================= BUTTON FUNCTIONS ================= */

bool GPIO_ButtonGetState(void)
{
    /* Button is active low */
    return ((GPIOC->IDR & (1U << 13)) == 0U);
}
