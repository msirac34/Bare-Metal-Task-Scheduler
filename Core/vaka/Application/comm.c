/*
 * comm.c
 *
 *  Created on: 19 Şub 2026
 *      Author: M. Sirac
 */

#include "comm.h"
#include "diagnostics.h"
#include "scheduler.h"
#include "task.h"
#include "uart_dma.h"
#include "packet.h"
#include "alarm.h"

extern uint8_t uart_data_buffer[6];
extern uint8_t g_rx_cmplt;
extern uint8_t g_tx_cmplt;

static uint32_t telemetry_counter = 0;
static uint8_t telemetry_buffer[256];

static uint8_t uart_tx_buffer[256];
static uint8_t requested_type;
static int async_task_id;

/* ================= INIT ================= */

void Comm_Init(void)
{
    async_task_id = Scheduler_AddEventTask(Task_AsyncHandler);
}

void Comm_SendTelemetry(void)
{
	Diagnostics_t *diag = Diagnostics_Get();

    /* Eğer TX hâlâ meşgulse yeni paket başlatma */
    if(!g_tx_cmplt)
        return;

    g_tx_cmplt = 0;



    uint16_t len = Packet_BuildTelemetry(telemetry_buffer,telemetry_counter);

    UART_DMA_TX_Config((uint32_t)telemetry_buffer, len);

    telemetry_counter++;
    diag->tx_packet_count++;
    diag->tx_byte_count += len;
}
/* ================= 50Hz ================= */

void Comm_Task50Hz(void)
{
	Diagnostics_t *diag = Diagnostics_Get();

    if(g_rx_cmplt)
    {

		g_rx_cmplt = 0;

		if(uart_data_buffer[0] != HEADER1 ||
		   uart_data_buffer[1] != HEADER2)
		{
			diag->header_error_count++;
			return;
		}

		uint8_t type = uart_data_buffer[2];
		uint8_t len  = uart_data_buffer[3];

		uint16_t crc_rx = uart_data_buffer[4 + len] | (uart_data_buffer[5 + len] << 8);

		uint16_t crc_calc = CRC16_Calc(&uart_data_buffer[2], 1 + 1 + len);

		if(crc_rx != crc_calc)
		{
			diag->crc_error_count++;
			return;
		}

		diag->rx_packet_count++;
		diag->rx_byte_count += (6 + len);

		requested_type = type;

		Scheduler_TriggerEvent(async_task_id);
    }

    Comm_SendTelemetry();
}

/* ================= ASYNC EVENT ================= */

void Comm_AsyncHandler(void)
{
	Diagnostics_t *diag = Diagnostics_Get();
    uint16_t len = 0;

    switch(requested_type)
    {
        case PACKET_TYPE_VERSION_REQ:
            len = Packet_BuildVersion(uart_tx_buffer);
            break;

        case PACKET_TYPE_COMM_DIAG_REQ:
            len = Packet_BuildCommDiag(uart_tx_buffer);
            break;

        case PACKET_TYPE_MCU_DIAG_REQ:
            len = Packet_BuildMCUDiag(uart_tx_buffer);
            Diagnostics_ClearResetReason();
            break;
        case PACKET_TYPE_ALARM_CLEAR_REQ:
			Alarm_Clear();
			break;

        default:
            return;
    }
    while(!g_tx_cmplt);
    UART_DMA_TX_Config((uint32_t)uart_tx_buffer, len);

    diag->tx_packet_count++;
    diag->tx_byte_count += len;
}

