/**
 * @file led.c
 * @brief LED PWM driver and accelerometer-based visualization.
 *
 * PWM generation:
 * - Uses TIM4 with ARR = LED_PWM_ARR_TICKS
 * - GPIO PD12..PD15 configured as AF2 (TIM4 channels 1..4)
 *
 * Visualization:
 * - Uses filtered acceleration vector from Diagnostics.
 * - Projects direction to X-Y plane and maps to four LEDs.
 *
 * Alarm behavior:
 * - Calls Alarm_Check() and if alarm is active, forces all LEDs on.
 *
 * @author M. Sirac
 * @date 17 Feb 2026
 */

#include "led.h"

#include "stm32f4xx.h"
#include <math.h>
#include "alarm.h"
#include "diagnostics.h"

/** @name PWM configuration
 *  @{
 */
#define LED_PWM_ARR_TICKS          (1000U)   /**< TIM4 ARR value */
#define LED_TIM_PSC_VALUE          (84U - 1U) /**< Example: 84 MHz / 84 = 1 MHz timer tick */
#define LED_DUTY_MAX_PERCENT       (100U)
/** @} */

/** @name Visualization constants
 *  @{
 */
#define LED_NORM_MIN               (0.01f)   /**< Avoid division by very small norm */
#define LED_FULL_BRIGHTNESS        (100U)
/** @} */

/** @name TIM4 PWM mode configuration (OCxM = 110b => PWM mode 1)
 *  @{
 */
#define TIM_OC_PWM_MODE1_BITS      (6U)
#define TIM_OC1M_PWM_MODE1         (TIM_OC_PWM_MODE1_BITS << TIM_CCMR1_OC1M_Pos)
#define TIM_OC2M_PWM_MODE1         (TIM_OC_PWM_MODE1_BITS << TIM_CCMR1_OC2M_Pos)
#define TIM_OC3M_PWM_MODE1         (TIM_OC_PWM_MODE1_BITS << TIM_CCMR2_OC3M_Pos)
#define TIM_OC4M_PWM_MODE1         (TIM_OC_PWM_MODE1_BITS << TIM_CCMR2_OC4M_Pos)
/** @} */

void LED_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    /* PD12..PD15 as Alternate Function */
    GPIOD->MODER &= ~(3U << 24);
    GPIOD->MODER |=  (2U << 24);

    GPIOD->MODER &= ~(3U << 26);
    GPIOD->MODER |=  (2U << 26);

    GPIOD->MODER &= ~(3U << 28);
    GPIOD->MODER |=  (2U << 28);

    GPIOD->MODER &= ~(3U << 30);
    GPIOD->MODER |=  (2U << 30);

    /* AF2 for TIM4 on PD12..PD15 */
    GPIOD->AFR[1] &= ~(0xFU << 16);
    GPIOD->AFR[1] |=  (2U << 16);

    GPIOD->AFR[1] &= ~(0xFU << 20);
    GPIOD->AFR[1] |=  (2U << 20);

    GPIOD->AFR[1] &= ~(0xFU << 24);
    GPIOD->AFR[1] |=  (2U << 24);

    GPIOD->AFR[1] &= ~(0xFU << 28);
    GPIOD->AFR[1] |=  (2U << 28);

    /* Timer base configuration */
    TIM4->PSC = LED_TIM_PSC_VALUE;
    TIM4->ARR = LED_PWM_ARR_TICKS;

    /* PWM Mode 1 for all channels */
    TIM4->CCMR1 |= TIM_OC1M_PWM_MODE1;
    TIM4->CCMR1 |= TIM_OC2M_PWM_MODE1;

    TIM4->CCMR2 |= TIM_OC3M_PWM_MODE1;
    TIM4->CCMR2 |= TIM_OC4M_PWM_MODE1;

    /* Enable outputs */
    TIM4->CCER |= TIM_CCER_CC1E;
    TIM4->CCER |= TIM_CCER_CC2E;
    TIM4->CCER |= TIM_CCER_CC3E;
    TIM4->CCER |= TIM_CCER_CC4E;

    /* Preload enable */
    TIM4->CCMR1 |= TIM_CCMR1_OC1PE;
    TIM4->CCMR1 |= TIM_CCMR1_OC2PE;
    TIM4->CCMR2 |= TIM_CCMR2_OC3PE;
    TIM4->CCMR2 |= TIM_CCMR2_OC4PE;

    TIM4->CR1 |= TIM_CR1_ARPE;
    TIM4->EGR |= TIM_EGR_UG;
    TIM4->CR1 |= TIM_CR1_CEN;

    /* Start with LEDs off */
    TIM4->CCR1 = 0U;
    TIM4->CCR2 = 0U;
    TIM4->CCR3 = 0U;
    TIM4->CCR4 = 0U;
}

void LED_SetBrightness(uint8_t led, uint8_t duty)
{
    /* Optional safety: clamp (behavior change only if duty>100, usually desired) */
    if (duty > LED_DUTY_MAX_PERCENT)
    {
        duty = LED_DUTY_MAX_PERCENT;
    }

    const uint32_t value = (LED_PWM_ARR_TICKS * (uint32_t)duty) / LED_DUTY_MAX_PERCENT;

    switch (led)
    {
        case LED_RIGHT:  TIM4->CCR1 = value; break;
        case LED_BOTTOM: TIM4->CCR2 = value; break;
        case LED_LEFT:   TIM4->CCR3 = value; break;
        case LED_TOP:    TIM4->CCR4 = value; break;
        default: break;
    }
}

void LED_Task(void)
{
    Diagnostics_t* diag = Diagnostics_Get();

    float x = diag->mems_filt_x;
    float y = diag->mems_filt_y;
    float z = diag->mems_filt_z;

    /* Alarm expects LSB samples (int16_t). */
    Alarm_Check((int16_t)x, (int16_t)y, (int16_t)z);

    if (Alarm_IsActive())
    {
        LED_SetBrightness(LED_LEFT, LED_FULL_BRIGHTNESS);
        LED_SetBrightness(LED_RIGHT, LED_FULL_BRIGHTNESS);
        LED_SetBrightness(LED_TOP, LED_FULL_BRIGHTNESS);
        LED_SetBrightness(LED_BOTTOM, LED_FULL_BRIGHTNESS);
        return;
    }

    float norm = sqrtf((x * x) + (y * y) + (z * z));
    if (norm < LED_NORM_MIN)
        return;

    x /= norm;
    y /= norm;

    uint8_t left   = (uint8_t)(((x > 0.0f) ?  x : 0.0f) * (float)LED_DUTY_MAX_PERCENT);
    uint8_t right  = (uint8_t)(((x < 0.0f) ? -x : 0.0f) * (float)LED_DUTY_MAX_PERCENT);

    uint8_t bottom = (uint8_t)(((y > 0.0f) ?  y : 0.0f) * (float)LED_DUTY_MAX_PERCENT);
    uint8_t top    = (uint8_t)(((y < 0.0f) ? -y : 0.0f) * (float)LED_DUTY_MAX_PERCENT);

    LED_SetBrightness(LED_LEFT, left);
    LED_SetBrightness(LED_RIGHT, right);
    LED_SetBrightness(LED_TOP, top);
    LED_SetBrightness(LED_BOTTOM, bottom);
}
