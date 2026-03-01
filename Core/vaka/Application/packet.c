/**
 * @file packet.c
 * @brief Packet builder implementation and CRC16.
 *
 * @author M. Sirac
 * @date 19 Feb 2026
 */

#include "packet.h"

#include "adc_dma.h"
#include "uart_dma.h"
#include "spi_dma.h"
#include "scheduler.h"
#include "config.h"
#include "diagnostics.h"

/* ===================== Little-endian writers ===================== */

static void WriteU32(uint8_t *buf, uint32_t val)
{
    buf[0] = (uint8_t)( val        & 0xFFU);
    buf[1] = (uint8_t)((val >> 8)  & 0xFFU);
    buf[2] = (uint8_t)((val >> 16) & 0xFFU);
    buf[3] = (uint8_t)((val >> 24) & 0xFFU);
}

static void WriteU16(uint8_t *buf, uint16_t val)
{
    buf[0] = (uint8_t)( val       & 0xFFU);
    buf[1] = (uint8_t)((val >> 8) & 0xFFU);
}

static void WriteI16(uint8_t *buf, int16_t val)
{
    WriteU16(buf, (uint16_t)val);
}

/* ===================== CRC16 ===================== */

uint16_t CRC16_Calc(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFFU;

    for (uint16_t i = 0; i < len; i++)
    {
        crc ^= (uint16_t)data[i];

        for (uint8_t j = 0; j < 8U; j++)
        {
            if (crc & 1U)
                crc = (uint16_t)((crc >> 1) ^ 0xA001U);
            else
                crc >>= 1;
        }
    }
    return crc;
}

/* ===================== Common helpers ===================== */

/**
 * @brief Finalize packet by writing LEN and CRC.
 *
 * Assumes buf[0..2] already set to header/type, buf[3] reserved for LEN.
 *
 * @param buf Packet buffer.
 * @param idx Current write index (first byte after payload).
 * @param data_start Index of first payload byte (buf[4] typically).
 * @return New idx after appending CRC.
 */
static uint16_t Packet_Finalize(uint8_t *buf, uint16_t idx, uint16_t data_start)
{
    const uint8_t data_len = (uint8_t)(idx - data_start);
    buf[3] = data_len;

    /* CRC over TYPE + LEN + PAYLOAD => starting at buf[2], length (2 + data_len) */
    const uint16_t crc = CRC16_Calc(&buf[2], (uint16_t)(2U + data_len));

    buf[idx++] = (uint8_t)(crc & 0xFFU);
    buf[idx++] = (uint8_t)(crc >> 8);

    return idx;
}

/* ===================== VERSION ===================== */

uint16_t Packet_BuildVersion(uint8_t *buf)
{
    uint16_t idx = 0;

    buf[idx++] = PACKET_HEADER1;
    buf[idx++] = PACKET_HEADER2;
    buf[idx++] = PACKET_TYPE_VERSION_RESP;

    const uint16_t data_start = idx + 1U; /* payload starts after LEN */
    idx++; /* reserve LEN */

    buf[idx++] = (uint8_t)FW_MAJOR;
    buf[idx++] = (uint8_t)FW_MINOR;

    WriteU16(&buf[idx], (uint16_t)BUILD_NUMBER);
    idx += 2U;

    return Packet_Finalize(buf, idx, data_start);
}

/* ===================== COMM DIAG ===================== */

uint16_t Packet_BuildCommDiag(uint8_t *buf)
{
    Diagnostics_t *diag = Diagnostics_Get();
    uint16_t idx = 0;

    buf[idx++] = PACKET_HEADER1;
    buf[idx++] = PACKET_HEADER2;
    buf[idx++] = PACKET_TYPE_COMM_DIAG_RESP;

    const uint16_t data_start = idx + 1U;
    idx++;

    WriteU32(&buf[idx], diag->tx_packet_count);     idx += 4U;
    WriteU32(&buf[idx], diag->rx_packet_count);     idx += 4U;
    WriteU32(&buf[idx], diag->tx_byte_count);       idx += 4U;
    WriteU32(&buf[idx], diag->rx_byte_count);       idx += 4U;
    WriteU32(&buf[idx], diag->header_error_count);  idx += 4U;
    WriteU32(&buf[idx], diag->crc_error_count);     idx += 4U;

    return Packet_Finalize(buf, idx, data_start);
}

/* ===================== MCU DIAG ===================== */

uint16_t Packet_BuildMCUDiag(uint8_t *buf)
{
    Diagnostics_t *diag = Diagnostics_Get();
    uint16_t idx = 0;

    buf[idx++] = PACKET_HEADER1;
    buf[idx++] = PACKET_HEADER2;
    buf[idx++] = PACKET_TYPE_MCU_DIAG_RESP;

    const uint16_t data_start = idx + 1U;
    idx++;

    /* Core */
    WriteU32(&buf[idx], diag->uptime_ms); idx += 4U;
    buf[idx++] = (uint8_t)diag->reset_reason;

    /* If cpu_load_percent is 0..10000, it needs U16. If you want 0..100, keep U8. */
    WriteU16(&buf[idx], diag->cpu_load_percent); idx += 2U;

    /* Task run count */
    for (uint8_t i = 0; i < PACKET_TASK_COUNT; i++)
    {
        WriteU32(&buf[idx], diag->task_run_count[i]);
        idx += 4U;
    }

    /* Task max time */
    for (uint8_t i = 0; i < PACKET_TASK_COUNT; i++)
    {
        WriteU16(&buf[idx], diag->task_time_max_us[i]);
        idx += 2U;
    }

    /* Task avg time */
    for (uint8_t i = 0; i < PACKET_TASK_COUNT; i++)
    {
        WriteU16(&buf[idx], diag->task_time_avg_us[i]);
        idx += 2U;
    }

    return Packet_Finalize(buf, idx, data_start);
}

/* ===================== TELEMETRY ===================== */

uint16_t Packet_BuildTelemetry(uint8_t *buf, uint32_t telemetry_counter)
{
    Diagnostics_t *diag = Diagnostics_Get();
    uint16_t idx = 0;

    buf[idx++] = PACKET_HEADER1;
    buf[idx++] = PACKET_HEADER2;
    buf[idx++] = PACKET_TYPE_TELEMETRY;

    const uint16_t data_start = idx + 1U;
    idx++;

    WriteU32(&buf[idx], diag->uptime_ms); idx += 4U;
    WriteU32(&buf[idx], telemetry_counter); idx += 4U;

    WriteI16(&buf[idx], diag->mems_raw_x);  idx += 2U;
    WriteI16(&buf[idx], diag->mems_raw_y);  idx += 2U;
    WriteI16(&buf[idx], diag->mems_raw_z);  idx += 2U;

    WriteI16(&buf[idx], diag->mems_filt_x); idx += 2U;
    WriteI16(&buf[idx], diag->mems_filt_y); idx += 2U;
    WriteI16(&buf[idx], diag->mems_filt_z); idx += 2U;

    WriteI16(&buf[idx], diag->temp_raw);      idx += 2U;
    WriteI16(&buf[idx], diag->temp_filtered); idx += 2U;

    uint8_t sensor_flags = 0U;
    if (diag->mems_valid) sensor_flags |= (uint8_t)PACKET_SENSOR_FLAG_MEMS_VALID;
    if (diag->temp_valid) sensor_flags |= (uint8_t)PACKET_SENSOR_FLAG_TEMP_VALID;
    buf[idx++] = sensor_flags;

    uint8_t dma_flags = 0;

    /* UART */
    if (!UART_DMA_IsTxComplete()) dma_flags |= TLM_DMA_UART_TX_BUSY;
    if (UART_DMA_IsRxComplete())  dma_flags |= TLM_DMA_UART_RX_READY;

    /* SPI/MEMS */
    if (SPI_DMA_IsBusy())         dma_flags |= TLM_DMA_SPI_BUSY;
    if (SPI_DMA_IsDataReady())	dma_flags |= TLM_DMA_MEMS_READY;

    if (ADC_DMA_IsActive())dma_flags |= TLM_DMA_ADC_ACTIVE;


    buf[idx++] = dma_flags;

    /* ===================== Scheduler flags ===================== */
    uint8_t sch_flags = 0U;

    /* 1) Deadline miss: any task missed at least once */
    uint32_t dm_sum = 0U;
    for (uint8_t i = 0; i < PERF_TASK_COUNT; i++)
    {
        dm_sum += diag->task_deadline_miss[i];
    }
    if (dm_sum > 0U)
    {
        sch_flags |= (uint8_t)TLM_SCH_DEADLINE_MISS;
    }

    /* 2) Frame overrun: 200 Hz frame duration exceeded budget */
    if ((uint32_t)diag->frame_time_us > (uint32_t)PERF_FRAME_PERIOD_US)
    {
        sch_flags |= (uint8_t)TLM_SCH_FRAME_OVERRUN;
    }

    buf[idx++] = sch_flags;

    WriteU16(&buf[idx], diag->loop_time_us);      idx += 2U;
    WriteU16(&buf[idx], diag->loop_time_avg_us);  idx += 2U;
    WriteU16(&buf[idx], diag->loop_time_max_us);  idx += 2U;

    WriteU16(&buf[idx], diag->cpu_load_percent);  idx += 2U;

    return Packet_Finalize(buf, idx, data_start);
}
