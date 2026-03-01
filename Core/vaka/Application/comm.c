/**
 * @file comm.c
 * @brief Communication module implementation (telemetry + async command handling).
 *
 * RX path:
 * - UART DMA RX fills COMM_RX_BUFFER_SIZE buffer.
 * - Comm_Task50Hz polls RX complete flag, validates header + CRC, then triggers async event.
 *
 * TX path:
 * - Telemetry is sent periodically (50 Hz task calls Comm_SendTelemetry()).
 * - Async responses are sent by Comm_AsyncHandler() without blocking.
 *
 * @note No busy-wait loops are used. If TX is busy, the handler returns and will retry later.
 *
 * @author M. Sirac
 * @date 19 Feb 2026
 */

#include "comm.h"

#include "systick.h"
#include "diagnostics.h"
#include "scheduler.h"
#include "task.h"
#include "uart_dma.h"
#include "packet.h"
#include "alarm.h"
#include "config.h"

/* ===================== Module-private state ===================== */

/** @brief Telemetry frame counter included in telemetry payload. */
static uint32_t s_telemetry_counter = 0;

/** @brief Telemetry build buffer. */
static uint8_t s_telemetry_buffer[COMM_TLM_BUFFER_SIZE];

/** @brief TX buffer for async responses. */
static uint8_t s_uart_tx_buffer[COMM_TX_BUFFER_SIZE];

/** @brief Last requested packet type. */
static uint8_t s_requested_type = 0;

/** @brief Set when a valid request is pending for async handler. */
static volatile uint8_t s_req_pending = 0;

/** @brief Scheduler task id for async event handler. */
static int s_async_task_id = -1;

/* Forward declarations */
static void Comm_SendTelemetry(void);

/* ===================== Public API ===================== */

void Comm_Init(void)
{
    s_async_task_id = Scheduler_AddEventTask(Task_AsyncHandler);
}

/**
 * @brief Send telemetry packet if TX is available.
 *
 * Telemetry is skipped if TX DMA is currently busy to avoid blocking and jitter.
 */
static void Comm_SendTelemetry(void)
{
    Diagnostics_t* diag = Diagnostics_Get();

    Diagnostics_UpdateUptime(GetTick());

    if (!UART_DMA_IsTxComplete())
        return;

    UART_DMA_ClearTxComplete();

    uint16_t len = Packet_BuildTelemetry(s_telemetry_buffer, s_telemetry_counter);

    UART_DMA_TX_Config((uint32_t)s_telemetry_buffer, len);

    s_telemetry_counter++;
    diag->tx_packet_count++;
    diag->tx_byte_count += len;
}

void Comm_Task50Hz(void)
{
    Diagnostics_t* diag = Diagnostics_Get();

    if (UART_DMA_IsRxComplete())
    {
        UART_DMA_ClearRxComplete();

        const uint8_t* rx = UART_DMA_GetRxBuffer();

        /* Basic header check */
        if (rx[0] != PACKET_HEADER1 || rx[1] != PACKET_HEADER2)
        {
            diag->header_error_count++;
            /* In a real system you might want resync logic here */
            goto send_tlm;
        }

        const uint8_t type = rx[2];
        const uint8_t len  = rx[3];

        /* NOTE: COMM_RX_BUFFER_SIZE is fixed (6) in your design.
           If you later allow variable-length commands, this must be updated. */

        const uint16_t crc_rx   = (uint16_t)(rx[4 + len] | (rx[5 + len] << 8));
        const uint16_t crc_calc = CRC16_Calc(&rx[2], (uint16_t)(1U + 1U + len));

        if (crc_rx != crc_calc)
        {
            diag->crc_error_count++;
            goto send_tlm;
        }

        diag->rx_packet_count++;
        diag->rx_byte_count += (uint32_t)(6U + len);

        /* Mailbox for async handler (coalesce behavior) */
        s_requested_type = type;
        s_req_pending = 1;

        Scheduler_TriggerEvent(s_async_task_id);
    }

send_tlm:
    Comm_SendTelemetry();
}

void Comm_AsyncHandler(void)
{
    Diagnostics_t* diag = Diagnostics_Get();

    /* No pending request -> nothing to do */
    if (!s_req_pending)
        return;

    /* TX busy -> try later (non-blocking) */
    if (!UART_DMA_IsTxComplete())
    {
    	Scheduler_TriggerEvent(s_async_task_id);
    	return;
    }


    /* Consume pending request */
    s_req_pending = 0;

    uint16_t out_len = 0;

    switch (s_requested_type)
    {
        case PACKET_TYPE_VERSION_REQ:
            out_len = Packet_BuildVersion(s_uart_tx_buffer);
            break;

        case PACKET_TYPE_COMM_DIAG_REQ:
            out_len = Packet_BuildCommDiag(s_uart_tx_buffer);
            break;

        case PACKET_TYPE_MCU_DIAG_REQ:
            out_len = Packet_BuildMCUDiag(s_uart_tx_buffer);
            Diagnostics_ClearResetReason();
            break;

        case PACKET_TYPE_ALARM_CLEAR_REQ:
            Alarm_Clear();
            return;

        default:
            return;
    }

    UART_DMA_ClearTxComplete();
    UART_DMA_TX_Config((uint32_t)s_uart_tx_buffer, out_len);

    diag->tx_packet_count++;
    diag->tx_byte_count += out_len;
}
