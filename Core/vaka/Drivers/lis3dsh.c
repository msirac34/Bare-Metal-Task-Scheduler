/**
 * @file lis3dsh.c
 * @brief LIS3DSH accelerometer configuration over SPI.
 *
 * Configures:
 * - CTRL_REG4: ODR = 400 Hz, X/Y/Z axes enabled
 * - FIFO_CTRL: Stream mode
 *
 * Chip Select: PE3 (active low)
 *
 * @author M. Sirac
 * @date 16 Feb 2026
 */

#include "lis3dsh.h"
#include "stm32f4xx.h"

/* ---- LIS3DSH register addresses ---- */
#define LIS3DSH_REG_CTRL4      (0x20U)
#define LIS3DSH_REG_FIFO_CTRL  (0x2EU)

/** @name CTRL_REG4 (0x20) quick configuration
 *  @brief Bit layout: [7:4]=ODR, bit3=BDU, bit2=Zen, bit1=Yen, bit0=Xen.
 *  @note ODR=0x7 corresponds to 400 Hz. Value becomes 0x77.
 *  @{
 */
#define LIS3DSH_CTRL4_ODR_400HZ_CODE     (0x7U)
#define LIS3DSH_CTRL4_ODR_Pos           (4U)
#define LIS3DSH_CTRL4_XEN               (1U << 0U)
#define LIS3DSH_CTRL4_YEN               (1U << 1U)
#define LIS3DSH_CTRL4_ZEN               (1U << 2U)

#define LIS3DSH_CTRL4_400HZ_XYZ_ENABLE   (uint8_t)((LIS3DSH_CTRL4_ODR_400HZ_CODE << LIS3DSH_CTRL4_ODR_Pos) | \
                                                   LIS3DSH_CTRL4_ZEN | LIS3DSH_CTRL4_YEN | LIS3DSH_CTRL4_XEN)
/** @} */

/** @name FIFO_CTRL (0x2E) quick configuration
 *  @brief Bit layout: [7:5]=FMODE, [4:0]=WTMP (watermark).
 *  @note FMODE=0x2 selects Stream mode. Value becomes 0x40 when WTMP=0.
 *  @{
 */
#define LIS3DSH_FIFO_FMODE_STREAM_CODE   (0x2U)
#define LIS3DSH_FIFO_FMODE_Pos           (5U)
#define LIS3DSH_FIFO_STREAM_MODE         (uint8_t)(LIS3DSH_FIFO_FMODE_STREAM_CODE << LIS3DSH_FIFO_FMODE_Pos)
/** @} */

/* ---- Chip Select (PE3) ---- */
#define LIS3DSH_CS_LOW()   do { GPIOE->BSRR = GPIO_BSRR_BR3; } while (0)
#define LIS3DSH_CS_HIGH()  do { GPIOE->BSRR = GPIO_BSRR_BS3; } while (0)

/**
 * @brief Busy-wait delay loop.
 * @param t Loop count (CPU-frequency dependent).
 * @warning Not time-accurate. Prefer SysTick-based delays if possible.
 */
static void Delay_Loop(volatile uint32_t t)
{
    while (t--) { /* busy wait */ }
}

/**
 * @brief Write a single LIS3DSH register over SPI1.
 * @param reg Register address.
 * @param data Data byte to write.
 */
static void LIS3DSH_WriteReg(uint8_t reg, uint8_t data)
{
    volatile uint8_t dummy;

    LIS3DSH_CS_LOW();

    while (!(SPI1->SR & SPI_SR_TXE)) { }
    *((volatile uint8_t*)&SPI1->DR) = reg;

    while (!(SPI1->SR & SPI_SR_RXNE)) { }
    dummy = *((volatile uint8_t*)&SPI1->DR);
    (void)dummy;

    while (!(SPI1->SR & SPI_SR_TXE)) { }
    *((volatile uint8_t*)&SPI1->DR) = data;

    while (!(SPI1->SR & SPI_SR_RXNE)) { }
    dummy = *((volatile uint8_t*)&SPI1->DR);
    (void)dummy;

    LIS3DSH_CS_HIGH();

    Delay_Loop(1000U);
}

void LIS3DSH_Init(void)
{
    /* CTRL_REG4: ODR=400Hz, X/Y/Z enable */
    LIS3DSH_WriteReg(LIS3DSH_REG_CTRL4, LIS3DSH_CTRL4_400HZ_XYZ_ENABLE);

    /* FIFO_CTRL: Stream mode, watermark=0 */
    LIS3DSH_WriteReg(LIS3DSH_REG_FIFO_CTRL, LIS3DSH_FIFO_STREAM_MODE);
}
