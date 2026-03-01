/**
 * @file iwdg.c
 * @brief Independent Watchdog (IWDG) driver implementation.
 *
 * Configuration notes:
 * Timeout is approximately:
 *   T ≈ (RLR + 1) * Prescaler / f_LSI
 *
 * Example:
 *   f_LSI ≈ 32 kHz, Prescaler=32 => tick ≈ 1 ms
 *   RLR=99 => ~100 ms
 *
 * @author M. Sirac
 * @date 11 Feb 2026
 */

#include "iwdg.h"
#include "stm32f4xx.h"

/** @name IWDG key values
 *  @{
 */
#define IWDG_KEY_ENABLE              (0x0000CCCCU)
#define IWDG_KEY_RELOAD              (0x0000AAAAU)
#define IWDG_KEY_WR_ACCESS_ENABLE    (0x00005555U)
/** @} */

/** @name IWDG configuration
 *  @{
 */
/* PR = 0b011 => prescaler 32 (verify with reference manual for your MCU) */
#define IWDG_PRESCALER_DIV_32        (0x00000003U)

/* Reload value (RLR). Timeout depends on LSI. */
#define IWDG_RELOAD_VALUE            (100U)
/** @} */

static uint8_t IWDG_IsReady(void);

void IWDG_Init(void)
{
    /* Enable IWDG */
    IWDG->KR = IWDG_KEY_ENABLE;

    /* Enable register write access */
    IWDG->KR = IWDG_KEY_WR_ACCESS_ENABLE;

    /* Set prescaler and reload */
    IWDG->PR  = IWDG_PRESCALER_DIV_32;
    IWDG->RLR = IWDG_RELOAD_VALUE;

    /* Wait until registers are updated */
    while (IWDG_IsReady() == 0U) { }

    /* Reload counter */
    IWDG->KR = IWDG_KEY_RELOAD;
}

static uint8_t IWDG_IsReady(void)
{
    return (READ_BIT(IWDG->SR, (IWDG_SR_PVU | IWDG_SR_RVU)) == 0U) ? 1U : 0U;
}

void IWDG_Refresh(void)
{
    IWDG->KR = IWDG_KEY_RELOAD;
}
