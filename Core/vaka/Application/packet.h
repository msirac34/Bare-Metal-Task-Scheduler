/*
 * packet.h
 *
 *  Created on: 19 Şub 2026
 *      Author: M. Sirac
 */

#ifndef PACKET_H_
#define PACKET_H_

#include <stdint.h>

#define HEADER1                     0xAA
#define HEADER2                     0x55

#define PACKET_TYPE_VERSION_REQ     0x01
#define PACKET_TYPE_VERSION_RESP    0x81

#define PACKET_TYPE_COMM_DIAG_REQ   0x02
#define PACKET_TYPE_COMM_DIAG_RESP  0x82

#define PACKET_TYPE_MCU_DIAG_REQ    0x03
#define PACKET_TYPE_MCU_DIAG_RESP   0x83

#define PACKET_TYPE_ALARM_CLEAR_REQ   0x04

#define PACKET_TYPE_TELEMETRY   0x10

#define FW_MAJOR        1
#define FW_MINOR        0
#define BUILD_NUMBER    9

uint16_t Packet_BuildVersion(uint8_t *buf);
uint16_t Packet_BuildCommDiag(uint8_t *buf);
uint16_t Packet_BuildMCUDiag(uint8_t *buf);
uint16_t Packet_BuildTelemetry(uint8_t *buf, uint32_t telemetry_counter);

uint16_t CRC16_Calc(uint8_t *data, uint16_t len);

#endif /* PACKET_H_ */
