/**
 * @file lis3dsh.h
 * @brief LIS3DSH accelerometer minimal configuration driver.
 *
 * Initializes LIS3DSH registers for desired ODR/axes and FIFO mode.
 *
 * @author M. Sirac
 * @date 16 Feb 2026
 */

#ifndef LIS3DSH_H_
#define LIS3DSH_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize LIS3DSH configuration registers.
 *
 * This function writes control registers over SPI.
 *
 * @pre SPI1 peripheral and PE3 (CS) GPIO must be initialized before calling.
 */
void LIS3DSH_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* LIS3DSH_H_ */
