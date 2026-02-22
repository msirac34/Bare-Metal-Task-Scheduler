/*
 * led.c
 *
 *  Created on: 17 Şub 2026
 *      Author: M. Sirac
 */

#include "led.h"

#include "stm32f4xx.h"
#include <math.h>
#include "alarm.h"
#include "diagnostics.h"

#define MAX_PWM 1000

void LED_Init(void)
{

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;

    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    GPIOD->MODER &= ~(3 << 24);
    GPIOD->MODER |=  (2 << 24);

    GPIOD->MODER &= ~(3 << 26);
    GPIOD->MODER |=  (2 << 26);

    GPIOD->MODER &= ~(3 << 28);
    GPIOD->MODER |=  (2 << 28);

    GPIOD->MODER &= ~(3 << 30);
    GPIOD->MODER |=  (2 << 30);

    GPIOD->AFR[1] &= ~(0xF << 16);
    GPIOD->AFR[1] |=  (2 << 16);

    GPIOD->AFR[1] &= ~(0xF << 20);
    GPIOD->AFR[1] |=  (2 << 20);

    GPIOD->AFR[1] &= ~(0xF << 24);
    GPIOD->AFR[1] |=  (2 << 24);

    GPIOD->AFR[1] &= ~(0xF << 28);
    GPIOD->AFR[1] |=  (2 << 28);

    TIM4->PSC = 84 - 1;

    TIM4->ARR = MAX_PWM;

    TIM4->CCMR1 |= (6 << 4);
    TIM4->CCMR1 |= (6 << 12);

    TIM4->CCMR2 |= (6 << 4);
    TIM4->CCMR2 |= (6 << 12);

    TIM4->CCER |= TIM_CCER_CC1E;
    TIM4->CCER |= TIM_CCER_CC2E;
    TIM4->CCER |= TIM_CCER_CC3E;
    TIM4->CCER |= TIM_CCER_CC4E;

    TIM4->CCMR1 |= TIM_CCMR1_OC1PE;
    TIM4->CCMR1 |= TIM_CCMR1_OC2PE;
    TIM4->CCMR2 |= TIM_CCMR2_OC3PE;
    TIM4->CCMR2 |= TIM_CCMR2_OC4PE;

    TIM4->CR1 |= TIM_CR1_ARPE;

    TIM4->EGR |= TIM_EGR_UG;

    TIM4->CR1 |= TIM_CR1_CEN;

    TIM4->CCR1 = 0;
    TIM4->CCR2 = 0;
    TIM4->CCR3 = 0;
    TIM4->CCR4 = 0;
}

void LED_SetBrightness(uint8_t led, uint8_t duty)
{

    uint32_t value = (MAX_PWM * duty) / 100;

    switch(led)
    {

        case LED_RIGHT:
        TIM4->CCR1 = value;
        break;

        case LED_BOTTOM:
        TIM4->CCR2 = value;
        break;

        case LED_LEFT:
        TIM4->CCR3 = value;
        break;

        case LED_TOP:
        TIM4->CCR4 = value;
        break;

    }

}

void LED_Task(void)
{

    Diagnostics_t* diag = Diagnostics_Get();
    float x = diag->mems_filt_x;
	float y = diag->mems_filt_y;
	float z = diag->mems_filt_z;

    Alarm_Check(diag->mems_filt_x, diag->mems_filt_y, diag->mems_filt_z);

    if(Alarm_IsActive())
    {
        LED_SetBrightness(LED_LEFT,100);
        LED_SetBrightness(LED_RIGHT,100);
        LED_SetBrightness(LED_TOP,100);
        LED_SetBrightness(LED_BOTTOM,100);
        return;
    }




    float norm = sqrtf(x*x + y*y + z*z);
    if(norm < 0.01f)
    	return;
    x /= norm;
    y /= norm;


    uint8_t left   = (uint8_t)( ( x > 0 ?  x : 0 ) * 100 );
    uint8_t right  = (uint8_t)( ( x < 0 ? -x : 0 ) * 100 );

    uint8_t bottom    = (uint8_t)( ( y > 0 ?  y : 0 ) * 100 );
    uint8_t top = (uint8_t)( ( y < 0 ? -y : 0 ) * 100 );


    LED_SetBrightness(LED_LEFT, left);
    LED_SetBrightness(LED_RIGHT, right);
    LED_SetBrightness(LED_TOP, top);
    LED_SetBrightness(LED_BOTTOM, bottom);

}
