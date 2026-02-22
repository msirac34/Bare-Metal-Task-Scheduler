/*
 * button.c
 *
 *  Created on: 17 Şub 2026
 *      Author: M. Sirac
 */

#include "button.h"

#include "scheduler.h"
#include "task.h"

static int button_task_id;

void Button_Init(void)
{

    /* GPIOA clock enable */
    RCC->AHB1ENR |= (1<<0);

    /* SYSCFG clock enable */
    RCC->APB2ENR |= (1<<14);

    /* PA0 input */
    GPIOA->MODER &= ~(3<<0);

    /* EXTI0 select PA0 */
    SYSCFG->EXTICR[0] &= ~(0xF<<0);

    /* Interrupt mask */
    EXTI->IMR |= (1<<0);

    /* Rising edge */
    EXTI->RTSR |= (1<<0);

    /* NVIC enable */
    NVIC_EnableIRQ(EXTI0_IRQn);

    button_task_id = Scheduler_AddEventTask(Task_ButtonEvent);
}

void EXTI0_IRQHandler(void)
{

    if(EXTI->PR & EXTI_PR_PR0)
    {

        Scheduler_TriggerEvent(button_task_id);

        EXTI->PR = EXTI_PR_PR0;
    }
}
