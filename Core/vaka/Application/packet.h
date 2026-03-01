/**
 * @file packet.h
 * @brief Packet format definitions and packet builder API.
 *
 * Packet format (common):
 * [0]  HEADER1 (0xAA)
 * [1]  HEADER2 (0x55)
 * [2]  TYPE
 * [3]  LEN  (payload length in bytes)
 * [4..] PAYLOAD (LEN bytes)
 * [end-2] CRC_L (CRC16 low byte)
 * [end-1] CRC_H (CRC16 high byte)
 *
 * CRC16:
 * - Polynomial: 0xA001 (Modbus style), init 0xFFFF
 * - Computed over: TYPE + LEN + PAYLOAD  => starting at buf[2], length (2 + LEN)
 *
 * @author M. Sirac
 * @date 19 Feb 2026
 */

#ifndef PACKET_H_
#define PACKET_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ===================== Frame header ===================== */

/** Packet header byte 1. */
#define PACKET_HEADER1                  0xAAU
/** Packet header byte 2. */
#define PACKET_HEADER2                  0x55U

/* ===================== Packet types ===================== */

/** Request: firmware version. */
#define PACKET_TYPE_VERSION_REQ         0x01U
/** Response: firmware version. */
#define PACKET_TYPE_VERSION_RESP        0x81U

/** Request: communication diagnostics. */
#define PACKET_TYPE_COMM_DIAG_REQ       0x02U
/** Response: communication diagnostics. */
#define PACKET_TYPE_COMM_DIAG_RESP      0x82U

/** Request: MCU/performance diagnostics. */
#define PACKET_TYPE_MCU_DIAG_REQ        0x03U
/** Response: MCU/performance diagnostics. */
#define PACKET_TYPE_MCU_DIAG_RESP       0x83U

/** Request: clear alarm. */
#define PACKET_TYPE_ALARM_CLEAR_REQ     0x04U

/** Telemetry packet (stream). */
#define PACKET_TYPE_TELEMETRY           0x10U

/* ===================== Telemetry flags ===================== */

/** Telemetry flag bit: MEMS valid. */
#define PACKET_SENSOR_FLAG_MEMS_VALID   (1U << 0)
/** Telemetry flag bit: temperature valid. */
#define PACKET_SENSOR_FLAG_TEMP_VALID   (1U << 1)

/* ===================== Firmware version ===================== */
/* Preferably move these to config.h or a version.h */
#define FW_MAJOR                        1U
#define FW_MINOR                        0U
#define BUILD_NUMBER                    11U

/** @name Telemetry DMA flags (byte)
 *  @{
 */
#define TLM_DMA_UART_TX_BUSY   (1U<<0)
#define TLM_DMA_UART_RX_READY  (1U<<1)
#define TLM_DMA_SPI_BUSY       (1U<<2)
#define TLM_DMA_MEMS_READY     (1U<<3)
#define TLM_DMA_ADC_ACTIVE     (1U<<4)
/** @} */

/** @name Telemetry scheduler flags (byte)
 *  @{
 */
#define TLM_SCH_DEADLINE_MISS     (1U << 0)
#define TLM_SCH_FRAME_OVERRUN     (1U << 1)
/** @} */

/* ===================== Application-specific constants ===================== */

/**
 * Number of periodic tasks included in MCU diagnostic packet.
 * Matches the application periodic task set: 1Hz..200Hz (7 tasks).
 */
#define PACKET_TASK_COUNT               7U

/* ===================== Packet builder API ===================== */

/**
 * @brief Build firmware version response packet.
 * @param buf Output buffer.
 * @return Total packet length in bytes.
 */
uint16_t Packet_BuildVersion(uint8_t *buf);

/**
 * @brief Build communication diagnostics response packet.
 * @param buf Output buffer.
 * @return Total packet length in bytes.
 */
uint16_t Packet_BuildCommDiag(uint8_t *buf);

/**
 * @brief Build MCU diagnostics response packet (uptime, reset, load, task stats).
 * @param buf Output buffer.
 * @return Total packet length in bytes.
 */
uint16_t Packet_BuildMCUDiag(uint8_t *buf);

/**
 * @brief Build telemetry packet.
 * @param buf Output buffer.
 * @param telemetry_counter Monotonic counter added to telemetry payload.
 * @return Total packet length in bytes.
 */
uint16_t Packet_BuildTelemetry(uint8_t *buf, uint32_t telemetry_counter);

/**
 * @brief Compute CRC16 over a byte buffer.
 * @param data Input buffer.
 * @param len  Number of bytes.
 * @return CRC16 value.
 */
uint16_t CRC16_Calc(const uint8_t *data, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /* PACKET_H_ */
