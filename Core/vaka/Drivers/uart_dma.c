/**
 * @file uart_dma.c
 * @brief UART2 DMA driver implementation (TX/RX).
 *
 * Notes:
 * - RX uses DMA circular mode with COMM_RX_BUFFER_SIZE bytes.
 * - ISR only sets internal flags; heavy work is deferred to scheduler tasks.
 *
 * @author M. Sirac
 * @date 19 Feb 2026
 */

#include "uart_dma.h"

#include "stm32f4xx.h"

/* ===================== Register / bit definitions ===================== */

#define UART2EN             (1U<<17)
#define GPIOAEN             (1U<<0)

#define CR1_TE              (1U<<3)
#define CR1_RE              (1U<<2)
#define CR1_UE              (1U<<13)

#define CR3_DMAT            (1U<<7)
#define CR3_DMAR            (1U<<6)

#define SR_TC               (1U<<6)

#define UART_BAUDRATE       115200U
#define UART2_PCLK_HZ       42000000U  /* TODO: derive from clock config */

#define DMA1EN              (1U<<21)
#define DMA_SCR_EN          (1U<<0)
#define DMA_SCR_MINC        (1U<<10)
#define DMA_SCR_CIRC        (1U<<8)
#define DMA_SCR_TCIE        (1U<<4)

#define HIFCR_CDMEIF5       (1U<<8)
#define HIFCR_CTEIF5        (1U<<9)
#define HIFCR_CTCIF5        (1U<<11)

#define HIFCR_CDMEIF6       (1U<<18)
#define HIFCR_CTEIF6        (1U<<19)
#define HIFCR_CTCIF6        (1U<<21)

#define HIFSR_TCIF5         (1U<<11)
#define HIFSR_TCIF6         (1U<<21)

/* ===================== Module-private state ===================== */

static uint16_t UART_Compute_Baudrate(uint32_t periph_clk, uint32_t baudrate);
static void UART_Set_Baudrate(uint32_t periph_clk, uint32_t baudrate);

/** @brief Internal RX buffer filled by DMA (circular). */
static uint8_t s_rx_buffer[COMM_RX_BUFFER_SIZE];

/** @brief RX complete flag set by DMA1_Stream5 IRQ. */
static volatile uint8_t s_rx_cmplt = 0;

/** @brief TX complete flag set by DMA1_Stream6 IRQ. */
static volatile uint8_t s_tx_cmplt = 1;

/* ===================== Public API ===================== */

void UART_DMA_Init(void)
{
    /* Enable GPIOA clock */
    RCC->AHB1ENR |= GPIOAEN;

    /* PA2 (TX) alternate function */
    GPIOA->MODER &= ~(3U << (2U*2U));
    GPIOA->MODER |=  (2U << (2U*2U));

    /* PA3 (RX) alternate function */
    GPIOA->MODER &= ~(3U << (3U*2U));
    GPIOA->MODER |=  (2U << (3U*2U));

    /* AF7 for USART2 on PA2/PA3 */
    GPIOA->AFR[0] &= ~(0xFU << 8);
    GPIOA->AFR[0] |=  (7U   << 8);
    GPIOA->AFR[0] &= ~(0xFU << 12);
    GPIOA->AFR[0] |=  (7U   << 12);

    /* PA2 high speed, push-pull, no pull */
    GPIOA->OSPEEDR |= (3U << (2U*2U));
    GPIOA->OTYPER  &= ~(1U << 2);
    GPIOA->PUPDR   &= ~(3U << (2U*2U));

    /* Enable USART2 clock */
    RCC->APB1ENR |= UART2EN;

    /* Configure baudrate */
    UART_Set_Baudrate(UART2_PCLK_HZ, UART_BAUDRATE);

    /* Enable DMA for TX and RX */
    USART2->CR3 = CR3_DMAT | CR3_DMAR;

    /* Enable TX and RX */
    USART2->CR1 = CR1_TE | CR1_RE;

    /* Clear TC flag */
    USART2->SR &= ~SR_TC;

    /* Enable UART */
    USART2->CR1 |= CR1_UE;

    /* Enable DMA1 clock */
    RCC->AHB1ENR |= DMA1EN;

    /* Enable DMA TX interrupt in NVIC (Stream6) */
    NVIC_EnableIRQ(DMA1_Stream6_IRQn);
}

void UART_DMA_RX_Config(void)
{
    /* Disable DMA stream 5 */
    DMA1_Stream5->CR &= ~DMA_SCR_EN;
    while (DMA1_Stream5->CR & DMA_SCR_EN) {}

    /* Clear interrupt flags for stream 5 */
    DMA1->HIFCR = HIFCR_CDMEIF5 | HIFCR_CTEIF5 | HIFCR_CTCIF5;

    /* Peripheral address */
    DMA1_Stream5->PAR = (uint32_t)(&(USART2->DR));

    /* Memory address */
    DMA1_Stream5->M0AR = (uint32_t)(&s_rx_buffer[0]);

    /* Number of transfers */
    DMA1_Stream5->NDTR = (uint16_t)COMM_RX_BUFFER_SIZE;

    /* Channel selection: Channel 4 (USART2_RX) -> bits 27:25 = 100 */
    DMA1_Stream5->CR &= ~((1U<<25) | (1U<<26) | (1U<<27));
    DMA1_Stream5->CR |=  (1U<<27);

    /* MINC */
    DMA1_Stream5->CR |= DMA_SCR_MINC;

    /* Circular mode */
    DMA1_Stream5->CR |= DMA_SCR_CIRC;

    /* Transfer complete interrupt */
    DMA1_Stream5->CR |= DMA_SCR_TCIE;

    /* Direction: Periph-to-mem (00) */
    DMA1_Stream5->CR &= ~((1U<<6) | (1U<<7));

    /* Enable stream */
    DMA1_Stream5->CR |= DMA_SCR_EN;

    /* Enable DMA RX interrupt in NVIC */
    NVIC_EnableIRQ(DMA1_Stream5_IRQn);
}

void UART_DMA_TX_Config(uint32_t msg_to_snd, uint32_t msg_len)
{
    /* Disable DMA stream 6 */
    DMA1_Stream6->CR &= ~DMA_SCR_EN;
    while (DMA1_Stream6->CR & DMA_SCR_EN) {}

    /* Clear interrupt flags for stream 6 */
    DMA1->HIFCR = HIFCR_CDMEIF6 | HIFCR_CTEIF6 | HIFCR_CTCIF6;

    /* Peripheral address */
    DMA1_Stream6->PAR = (uint32_t)(&(USART2->DR));

    /* Memory address */
    DMA1_Stream6->M0AR = msg_to_snd;

    /* Transfer length */
    DMA1_Stream6->NDTR = msg_len;

    /* Channel selection: Channel 4 (USART2_TX) */
    DMA1_Stream6->CR &= ~((1U<<25) | (1U<<26) | (1U<<27));
    DMA1_Stream6->CR |=  (1U<<27);

    /* MINC */
    DMA1_Stream6->CR |= DMA_SCR_MINC;

    /* Direction: Mem-to-periph (01) */
    DMA1_Stream6->CR |=  (1U<<6);
    DMA1_Stream6->CR &= ~(1U<<7);

    /* Transfer complete interrupt */
    DMA1_Stream6->CR |= DMA_SCR_TCIE;

    /* Enable stream */
    DMA1_Stream6->CR |= DMA_SCR_EN;
}

const uint8_t* UART_DMA_GetRxBuffer(void)
{
    return &s_rx_buffer[0];
}

uint8_t UART_DMA_IsRxComplete(void)
{
    return (uint8_t)s_rx_cmplt;
}

void UART_DMA_ClearRxComplete(void)
{
    s_rx_cmplt = 0;
}

uint8_t UART_DMA_IsTxComplete(void)
{
    return (uint8_t)s_tx_cmplt;
}

void UART_DMA_ClearTxComplete(void)
{
    s_tx_cmplt = 0;
}

/* ===================== Private helpers ===================== */

static uint16_t UART_Compute_Baudrate(uint32_t periph_clk, uint32_t baudrate)
{
    return (uint16_t)((periph_clk + (baudrate/2U)) / baudrate);
}

static void UART_Set_Baudrate(uint32_t periph_clk, uint32_t baudrate)
{
    USART2->BRR = UART_Compute_Baudrate(periph_clk, baudrate);
}

/* ===================== IRQ handlers ===================== */

/**
 * @brief DMA1 Stream6 interrupt handler (USART2_TX).
 *
 * Sets TX complete flag and clears DMA TC flag.
 */
void DMA1_Stream6_IRQHandler(void)
{
    if (DMA1->HISR & HIFSR_TCIF6)
    {
        s_tx_cmplt = 1;
        DMA1->HIFCR |= HIFCR_CTCIF6;
    }
}

/**
 * @brief DMA1 Stream5 interrupt handler (USART2_RX).
 *
 * Sets RX complete flag when RX buffer has been filled once (TC event) and clears DMA TC flag.
 */
void DMA1_Stream5_IRQHandler(void)
{
    if (DMA1->HISR & HIFSR_TCIF5)
    {
        s_rx_cmplt = 1;
        DMA1->HIFCR |= HIFCR_CTCIF5;
    }
}
