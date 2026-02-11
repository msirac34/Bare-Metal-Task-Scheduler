/*
 * task.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "systick.h"
#include "task.h"
#include "scheduler.h"

int main(void)
{
    SysTick_Init();

    while (1)
    {
        Scheduler_Run();
    }
}
