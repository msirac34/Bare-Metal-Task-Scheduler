/*
 * iwdg.c
 *
 *  Created on: 11 Şub 2026
 *      Author: M. Sirac
 */

#include "iwdg.h"

#include "stm32f4xx.h"

/* Key definitions */
#define IWDG_KEY_ENABLE              0x0000CCCCU
#define IWDG_KEY_RELOAD              0x0000AAAAU
#define IWDG_KEY_WR_ACCESS_ENABLE    0x00005555U

/* Configuration for 100 ms timeout (LSI ≈ 32 kHz) */
#define IWDG_PRESCALER_32            0x00000003U
#define IWDG_RELOAD_VALUE            100U

static uint8_t IWDG_IsReady(void);

void IWDG_Init(void)
{
	/*Enable the IWDG by writing 0x0000CCCC in the IWDG_KR register*/
	IWDG->KR = IWDG_KEY_ENABLE;

	/*Enable register access by writing 0x0000 5555 in the IWDG_KR register*/
	IWDG->KR = IWDG_KEY_WR_ACCESS_ENABLE;

	/*Set the IWDG Prescaler*/
	IWDG->PR =  IWDG_PRESCALER_32;

	/*Set the reload register (IWDG_RLR) to the largest value 0xFFF*/
	IWDG->RLR = IWDG_RELOAD_VALUE;

	/*Wait for the registers to be updated (IWDG_SR = 0x0000 0000)*/
	while(IWDG_IsReady() != 1){}

	/*Refresh the counter value with IWDG_KR (IWDG_KR = 0x0000 AAAA)*/
	IWDG->KR = IWDG_KEY_RELOAD;
}


static uint8_t IWDG_IsReady(void)
{
 return ((READ_BIT(IWDG->SR, IWDG_SR_PVU | IWDG_SR_RVU) == 0U) ? 1UL : 0UL);
}

void IWDG_Refresh(void)
{
    IWDG->KR = IWDG_KEY_RELOAD;
}

