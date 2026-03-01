/**
 * @file spi_dma.c
 * @brief SPI1 + DMA2 circular MEMS readout driver implementation.
 *
 * Hardware:
 * - SPI1 on PA5(SCK), PA6(MISO), PA7(MOSI) AF5
 * - CS on PE3 (manual control)
 * - DMA2 Stream2 (RX), Stream3 (TX), Channel 3
 *
 * @author M. Sirac
 * @date 12 Feb 2026
 */

#include "spi_dma.h"
#include "stm32f4xx.h"

/** @name LIS3DSH SPI command masks
 *  @{
 */
#define LIS3DSH_SPI_READ_MASK         (0x80U)  /**< READ bit */
#define LIS3DSH_SPI_AUTO_INC_MASK     (0x40U)  /**< Auto-increment for multi-byte */
#define LIS3DSH_REG_OUT_X_L           (0x28U)  /**< Start address of output registers */
/** @} */

/** @brief 6-byte output frame: XL,XH,YL,YH,ZL,ZH (OUT_X_L..OUT_Z_H). */
#define SPI_DMA_FRAME_SIZE            (6U)

/** @brief Burst-read command for output registers (OUT_X_L..OUT_Z_H). */
#define LIS3DSH_CMD_READ_OUT_XYZ      (uint8_t)(LIS3DSH_SPI_READ_MASK | \
                                                LIS3DSH_SPI_AUTO_INC_MASK | \
                                                LIS3DSH_REG_OUT_X_L)

/* ---- Chip Select (PE3) ---- */
#define MEMS_CS_LOW()   do { GPIOE->BSRR = GPIO_BSRR_BR3; } while (0)
#define MEMS_CS_HIGH()  do { GPIOE->BSRR = GPIO_BSRR_BS3; } while (0)

/**
 * @brief SPI TX command frame for LIS3DSH burst read.
 *
 * First byte combines:
 * - READ bit (0x80)
 * - Auto-increment bit (0x40) for multi-byte read
 * - Start address OUT_X_L (0x28)
 *
 * Therefore: 0x80 | 0x40 | 0x28 = 0xE8.
 *
 * The sensor then returns 6 bytes from OUT_X_L..OUT_Z_H:
 * XL, XH, YL, YH, ZL, ZH.
 */

static uint8_t tx_buffer[SPI_DMA_FRAME_SIZE] = { LIS3DSH_CMD_READ_OUT_XYZ, 0U, 0U, 0U, 0U, 0U };

static volatile uint8_t rx_buffer[SPI_DMA_FRAME_SIZE];
static volatile uint8_t mems_data_ready = 0U;

uint8_t SPI_DMA_IsDataReady(void) { return mems_data_ready; }
void SPI_DMA_ClearDataReady(void) { mems_data_ready = 0U; }

const uint8_t* SPI_DMA_GetRxBuffer(void) { return (const uint8_t*)rx_buffer; }

uint8_t SPI_DMA_IsBusy(void)
{
    uint8_t rx_en = (DMA2_Stream2->CR & DMA_SxCR_EN) ? 1U : 0U;
    uint8_t tx_en = (DMA2_Stream3->CR & DMA_SxCR_EN) ? 1U : 0U;
    return (uint8_t)((rx_en && tx_en) ? 1U : 0U);
}

void SPI_DMA_Init(void)
{
    /* Enable clocks */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;

    /* PA5/PA6/PA7 AF5 */
    GPIOA->MODER &= ~((3U << (5U*2U)) | (3U << (6U*2U)) | (3U << (7U*2U)));
    GPIOA->MODER |=  ((2U << (5U*2U)) | (2U << (6U*2U)) | (2U << (7U*2U)));

    GPIOA->AFR[0] &= ~((0xFU << (5U*4U)) | (0xFU << (6U*4U)) | (0xFU << (7U*4U)));
    GPIOA->AFR[0] |=  ((5U  << (5U*4U)) | (5U  << (6U*4U)) | (5U  << (7U*4U)));

    /* PE3 output for CS */
    GPIOE->MODER &= ~(3U << (3U*2U));
    GPIOE->MODER |=  (1U << (3U*2U));
    MEMS_CS_HIGH();

    /* SPI configuration */
    SPI1->CR1 = 0U;
    SPI1->CR1 |= SPI_CR1_MSTR;
    SPI1->CR1 |= (SPI_CR1_SSI | SPI_CR1_SSM);

    /* Baud rate: project-specific (comment matches code) */
    SPI1->CR1 |= SPI_CR1_BR_0; /* fPCLK/4 (depending on BR bits), verify */

    /* CPOL/CPHA: project-specific - ensure comment matches actual requirements */
    SPI1->CR1 |= SPI_CR1_CPOL;
    SPI1->CR1 |= SPI_CR1_CPHA;

    SPI1->CR2 = 0U;
    SPI1->CR2 |= (SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN);

    SPI1->CR1 |= SPI_CR1_SPE;

    /* DMA RX: Stream2 Channel3 */
    NVIC_EnableIRQ(DMA2_Stream2_IRQn);

    DMA2_Stream2->CR &= ~DMA_SxCR_EN;
    while (DMA2_Stream2->CR & DMA_SxCR_EN) { }

    DMA2->LIFCR = (DMA_LIFCR_CDMEIF2 | DMA_LIFCR_CTEIF2 | DMA_LIFCR_CTCIF2);

    DMA2_Stream2->PAR  = (uint32_t)&SPI1->DR;
    DMA2_Stream2->M0AR = (uint32_t)rx_buffer;
    DMA2_Stream2->NDTR = SPI_DMA_FRAME_SIZE;

    DMA2_Stream2->CR = 0U;
    DMA2_Stream2->CR |= (3U << DMA_SxCR_CHSEL_Pos); /* Channel 3 */
    DMA2_Stream2->CR |= DMA_SxCR_MINC;
    DMA2_Stream2->CR |= DMA_SxCR_CIRC;
    DMA2_Stream2->CR |= DMA_SxCR_TCIE;

    /* DMA TX: Stream3 Channel3 */
    DMA2_Stream3->CR &= ~DMA_SxCR_EN;
    while (DMA2_Stream3->CR & DMA_SxCR_EN) { }

    DMA2_Stream3->PAR  = (uint32_t)&SPI1->DR;
    DMA2_Stream3->M0AR = (uint32_t)tx_buffer;
    DMA2_Stream3->NDTR = SPI_DMA_FRAME_SIZE;

    DMA2_Stream3->CR = 0U;
    DMA2_Stream3->CR |= (3U << DMA_SxCR_CHSEL_Pos); /* Channel 3 */
    DMA2_Stream3->CR |= DMA_SxCR_DIR_0; /* Memory-to-peripheral */
    DMA2_Stream3->CR |= DMA_SxCR_MINC;
    DMA2_Stream3->CR |= DMA_SxCR_CIRC;
}

void SPI_DMA_Start(void)
{
    mems_data_ready = 0U;

    DMA2_Stream2->CR |= DMA_SxCR_EN;
    DMA2_Stream3->CR |= DMA_SxCR_EN;

    /* Keep CS low during circular streaming (project-specific) */
    MEMS_CS_LOW();
}

void DMA2_Stream2_IRQHandler(void)
{
    if (DMA2->LISR & DMA_LISR_TCIF2)
    {
        DMA2->LIFCR = DMA_LIFCR_CTCIF2;
        mems_data_ready = 1U;
    }
}
