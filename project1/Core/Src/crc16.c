/**
 * @file crc16.c
 * @brief CRC-16 Modbus: полином 0xA001 (reflected 0x8005), начальное значение 0xFFFF.
 */
#include "crc16.h"

uint16_t CRC16_UpdateByte(uint16_t crc, uint8_t byte)
{
  crc ^= (uint16_t)byte;
  for (uint8_t bit = 0U; bit < 8U; bit++)
  {
    if ((crc & 0x0001U) != 0U)
    {
      crc = (uint16_t)((crc >> 1) ^ 0xA001U);
    }
    else
    {
      crc >>= 1;
    }
  }

  return crc;
}

uint16_t CRC16_Calculate(const uint8_t *data, uint32_t length)
{
  uint16_t crc = 0xFFFFU;

  for (uint32_t i = 0U; i < length; i++)
  {
    crc = CRC16_UpdateByte(crc, data[i]);
  }

  return crc;
}
