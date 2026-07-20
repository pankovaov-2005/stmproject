/**
 * @file crc16.h
 * @brief Программный расчёт CRC-16 Modbus (poly 0x8005, init 0xFFFF).
 *
 * Аппаратный CRC STM32F401 — CRC-32, поэтому для протокола используем ПО.
 */
#ifndef CRC16_H
#define CRC16_H

#include <stdint.h>

uint16_t CRC16_Calculate(const uint8_t *data, uint32_t length);

#endif /* CRC16_H */
