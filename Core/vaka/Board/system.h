/**
 * @file system.h
 * @brief System-level initialization (FPU and system clock).
 *
 * Provides minimal system setup functions for STM32F4:
 * - FPU access enable
 * - System clock configuration (HSE + PLL)
 *
 * @author M. Sirac
 * @date 20 Feb 2026
 */

#ifndef SYSTEM_H_
#define SYSTEM_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Enable full access to the Floating Point Unit (FPU).
 *
 * Sets CP10 and CP11 to full access in SCB->CPACR.
 *
 * @note Should be called early during startup, before any floating-point operations.
 */
void FPU_Enable(void);

/**
 * @brief Configure system clock to 168 MHz using HSE and PLL.
 *
 * Expected configuration:
 * - HSE = 8 MHz
 * - PLLM = 8
 * - PLLN = 336
 * - PLLP = 2
 * - PLLQ = 7
 * - AHB = 168 MHz, APB1 = 42 MHz, APB2 = 84 MHz
 */
void Clock_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_H_ */
