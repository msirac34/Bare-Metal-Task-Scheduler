/**
 * @file button.c
 * @brief External interrupt button driver (PA0 / EXTI0).
 *
 * Hardware:
 * - Button input: PA0
 * - EXTI line: EXTI0
 *
 * On EXTI0 IRQ, this module triggers a scheduler event task (Task_ButtonEvent).
 *
 * @author M. Sirac
 * @date 17 Feb 2026
 */

#include "button.h"

#include "stm32f4xx.h"
#include "scheduler.h"
#include "task.h"

static volatile int button_task_id;

void Button_Init(void)
{
    /* GPIOA clock enable */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    /* SYSCFG clock enable */
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    /* PA0 input */
    GPIOA->MODER &= ~(GPIO_MODER_MODER0_Msk);

    /* EXTI0 select PA0 (EXTICR1 line0 = 0000 -> Port A) */
    SYSCFG->EXTICR[0] &= ~(SYSCFG_EXTICR1_EXTI0_Msk);

    /* Interrupt mask for EXTI0 */
    EXTI->IMR |= EXTI_IMR_MR0;

    /* Rising edge trigger */
    EXTI->RTSR |= EXTI_RTSR_TR0;

    /* NVIC enable */
    NVIC_EnableIRQ(EXTI0_IRQn);

    button_task_id = Scheduler_AddEventTask(Task_ButtonEvent);
}

void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & EXTI_PR_PR0)
    {
        Scheduler_TriggerEvent((int)button_task_id);

        /* Clear pending */
        EXTI->PR = EXTI_PR_PR0;
    }
}
