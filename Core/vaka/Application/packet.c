/*
 * packet.c
 *
 *  Created on: 19 Şub 2026
 *      Author: M. Sirac
 */

#include "packet.h"

#include "acceleration.h"
#include "diagnostics.h"

static void WriteU32(uint8_t *buf, uint32_t val)
{
    buf[0] = val & 0xFF;
    buf[1] = (val >> 8);
    buf[2] = (val >> 16);
    buf[3] = (val >> 24);
}

static void WriteU16(uint8_t *buf, uint16_t val)
{
    buf[0] = val & 0xFF;
    buf[1] = (val >> 8);
}

static void WriteI16(uint8_t *buf, int16_t val)
{
    buf[0] = val & 0xFF;
    buf[1] = (val >> 8);
}

/* CRC GLOBAL olmalı */

uint16_t CRC16_Calc(uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;

    for(uint16_t i = 0; i < len; i++)
    {
        crc ^= data[i];

        for(uint8_t j = 0; j < 8; j++)
        {
            if(crc & 1)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }
    return crc;
}

/* ================= VERSION ================= */

uint16_t Packet_BuildVersion(uint8_t *buf)
{
    uint16_t idx = 0;

    buf[idx++] = HEADER1;
    buf[idx++] = HEADER2;
    buf[idx++] = PACKET_TYPE_VERSION_RESP;
    uint16_t data_start = idx + 1;
    idx++;

    buf[idx++] = FW_MAJOR;
    buf[idx++] = FW_MINOR;

    buf[idx++] = BUILD_NUMBER & 0xFF;
    buf[idx++] = BUILD_NUMBER >> 8;

    uint8_t data_len = idx - (data_start);
    buf[3] = data_len;

    uint16_t crc = CRC16_Calc(&buf[2], 1 + 1 + 4);

    buf[idx++] = crc & 0xFF;
    buf[idx++] = crc >> 8;

    return idx;
}

/* ================= COMM DIAG ================= */

uint16_t Packet_BuildCommDiag(uint8_t *buf)
{
	Diagnostics_t *diag = Diagnostics_Get();

    uint16_t idx = 0;

    buf[idx++] = HEADER1;
    buf[idx++] = HEADER2;
    buf[idx++] = PACKET_TYPE_COMM_DIAG_RESP;

    uint16_t data_start = idx + 1;
    idx++;

    WriteU32(&buf[idx], diag->tx_packet_count); idx += 4;
    WriteU32(&buf[idx], diag->rx_packet_count); idx += 4;
    WriteU32(&buf[idx], diag->tx_byte_count);   idx += 4;
    WriteU32(&buf[idx], diag->rx_byte_count);   idx += 4;
    WriteU32(&buf[idx], diag->header_error_count); idx += 4;
    WriteU32(&buf[idx], diag->crc_error_count); idx += 4;

    uint8_t data_len = idx - (data_start);
    buf[3] = data_len;

    uint16_t crc = CRC16_Calc(&buf[2], 1 + 1 + 24);

    buf[idx++] = crc & 0xFF;
    buf[idx++] = crc >> 8;

    return idx;
}

/* ================= MCU DIAG ================= */

uint16_t Packet_BuildMCUDiag(uint8_t *buf)
{
    Diagnostics_t *diag = Diagnostics_Get();
    uint16_t idx = 0;

    buf[idx++] = HEADER1;
    buf[idx++] = HEADER2;
    buf[idx++] = PACKET_TYPE_MCU_DIAG_RESP;

    uint16_t data_start = idx + 1; // data_len sonrası başlangıç
    idx++; // data_len için yer ayır

    /* --- Core --- */
    WriteU32(&buf[idx], diag->uptime_ms);
    idx += 4;

    buf[idx++] = (uint8_t)diag->reset_reason;
    buf[idx++] = diag->cpu_load_percent;

    /* --- Task Run Count --- */
    for(uint8_t i = 0; i < 7; i++)
    {
        WriteU32(&buf[idx], diag->task_run_count[i]);
        idx += 4;
    }

    /* --- Task Max Time --- */
    for(uint8_t i = 0; i < 7; i++)
    {
        WriteU16(&buf[idx], diag->task_time_max_us[i]);
        idx += 2;
    }

    /* --- Task Avg Time --- */
    for(uint8_t i = 0; i < 7; i++)
    {
        WriteU16(&buf[idx], diag->task_time_avg_us[i]);
        idx += 2;
    }

    /* --- Data Length hesapla --- */
    uint8_t data_len = idx - (data_start);
    buf[3] = data_len;

    /* --- CRC --- */
    uint16_t crc = CRC16_Calc(&buf[2], 1 + 1 + data_len);

    buf[idx++] = crc & 0xFF;
    buf[idx++] = crc >> 8;

    return idx;
}

uint16_t Packet_BuildTelemetry(uint8_t *buf, uint32_t telemetry_counter)
{
    Diagnostics_t *diag = Diagnostics_Get();

    uint16_t idx = 0;

    buf[idx++] = HEADER1;
    buf[idx++] = HEADER2;
    buf[idx++] = PACKET_TYPE_TELEMETRY;

    uint16_t data_start = idx + 1;
            idx++;

    WriteU32(&buf[idx], diag->uptime_ms);
    idx += 4;

    WriteU32(&buf[idx], telemetry_counter);
    idx += 4;

    WriteI16(&buf[idx], diag->mems_raw_x); idx += 2;
    WriteI16(&buf[idx], diag->mems_raw_y); idx += 2;
    WriteI16(&buf[idx], diag->mems_raw_z); idx += 2;

    WriteI16(&buf[idx], diag->mems_filt_x); idx += 2;
    WriteI16(&buf[idx], diag->mems_filt_y); idx += 2;
    WriteI16(&buf[idx], diag->mems_filt_z); idx += 2;

    WriteI16(&buf[idx], diag->temp_raw); idx += 2;
    WriteI16(&buf[idx], diag->temp_filtered); idx += 2;

    uint8_t sensor_flags = 0;
    if(diag->mems_valid) sensor_flags |= (1<<0);
    if(diag->temp_valid) sensor_flags |= (1<<1);
    buf[idx++] = sensor_flags;

    buf[idx++] = 0;  /* DMA flags */
    buf[idx++] = 0;  /* Scheduler flags */

    WriteU16(&buf[idx], diag->loop_time_us); idx += 2;
    WriteU16(&buf[idx], diag->loop_time_avg_us); idx += 2;
    WriteU16(&buf[idx], diag->loop_time_max_us); idx += 2;

    WriteU16(&buf[idx], diag->cpu_load_percent); idx += 2;

    uint8_t data_len = idx - (data_start);
    buf[3] = data_len;

    uint16_t crc = CRC16_Calc(&buf[2], 1 + 1 + data_len);

    buf[idx++] = crc & 0xFF;
    buf[idx++] = crc >> 8;

    return idx;
}

