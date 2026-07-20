/**
 * @file spi_blob.c
 * @brief Генерация тестовых блобов, по-блочная сборка и итоговый CRC16.
 */
#include "spi_blob.h"
#include "crc16.h"
#include <string.h>

static uint8_t SPI_Blob_GetByte(uint8_t data, uint32_t index)
{
  return (uint8_t)(data + (uint8_t)(index * 7U) + (uint8_t)(index >> 3));
}

static uint16_t SPI_Blob_CalculateSeedCrc(uint8_t data)
{
  uint16_t crc = 0xFFFFU;

  for (uint32_t i = 0U; i < SPI_BLOB_SIZE; i++)
  {
    crc = CRC16_UpdateByte(crc, SPI_Blob_GetByte(data, i));
  }

  return crc;
}

void SPI_Blob_Init(SpiBlob_t *master_blob, SpiBlob_t *slave_blob)
{
  master_blob->data = 0x10U;
  master_blob->crc16 = SPI_Blob_CalculateSeedCrc(master_blob->data);

  slave_blob->data = 0xA0U;
  slave_blob->crc16 = SPI_Blob_CalculateSeedCrc(slave_blob->data);
}

void SPI_RxAssembler_Init(SpiRxAssembler_t *assembler)
{
  memset(assembler->buffer, 0, SPI_BLOB_SIZE);
  memset(assembler->received, 0, SPI_BLOCK_COUNT);
  assembler->received_count = 0U;
}

void SPI_RxAssembler_StoreBlock(SpiRxAssembler_t *assembler, uint16_t block_idx,
                                const uint8_t *block_data)
{
  if (block_idx >= SPI_BLOCK_COUNT)
  {
    return;
  }

  if (assembler->received[block_idx] == 0U)
  {
    assembler->received[block_idx] = 1U;
    assembler->received_count++;
  }

  memcpy(&assembler->buffer[block_idx * SPI_BLOCK_SIZE], block_data, SPI_BLOCK_SIZE);
}

bool SPI_RxAssembler_IsComplete(const SpiRxAssembler_t *assembler)
{
  return (assembler->received_count >= SPI_BLOCK_COUNT);
}

void SPI_Blob_CopyBlock(const SpiBlob_t *blob, uint16_t block_idx, uint8_t *dst)
{
  if (block_idx >= SPI_BLOCK_COUNT)
  {
    memset(dst, 0, SPI_BLOCK_SIZE);
    return;
  }

  const uint32_t base = (uint32_t)block_idx * SPI_BLOCK_SIZE;

  for (uint32_t i = 0U; i < SPI_BLOCK_SIZE; i++)
  {
    dst[i] = SPI_Blob_GetByte(blob->data, base + i);
  }
}

uint16_t SPI_RxAssembler_CalculateCrc(const SpiRxAssembler_t *assembler)
{
  return CRC16_Calculate(assembler->buffer, SPI_BLOB_SIZE);
}
