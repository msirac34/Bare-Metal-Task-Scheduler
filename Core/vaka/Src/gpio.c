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

    // Enable GPIOA clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    // Configuring PA5, PA6, PA7 in alternate function mode
    GPIOA->MODER |= (GPIO_MODER_MODER5_1 | GPIO_MODER_MODER6_1 | GPIO_MODER_MODER7_1);

    // Select AF5 for SPI on PA5, PA6, PA7
    GPIOA->AFR[0] |= (GPIO_AFRL_AFSEL5_2 | GPIO_AFRL_AFSEL5_0
                     | GPIO_AFRL_AFSEL6_2 | GPIO_AFRL_AFSEL6_0
                     | GPIO_AFRL_AFSEL7_2 | GPIO_AFRL_AFSEL7_0);

    // Enable GPIOE clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN;

    // Since PE3 is CS, it needs to be configured in Output Mode
    GPIOE->MODER |= GPIO_MODER_MODER3_0;

    GPIOA->OSPEEDR |= ( GPIO_OSPEEDER_OSPEEDR5_0 | GPIO_OSPEEDER_OSPEEDR6_0 |
                        GPIO_OSPEEDER_OSPEEDR7_0);

    GPIOA->PUPDR |= (GPIO_PUPDR_PUPD5_1 | GPIO_PUPDR_PUPD6_1 | GPIO_PUPDR_PUPD7_1);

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
