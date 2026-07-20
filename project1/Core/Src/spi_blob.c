/**
 * @file spi_blob.c
 * @brief Генерация тестовых блобов, по-блочная сборка и итоговый CRC16.
 */
#include "spi_blob.h"
#include "crc16.h"
#include <string.h>

static void SPI_Blob_FillPattern(SpiBlob_t *blob, uint8_t seed)
{
  for (uint32_t i = 0U; i < SPI_BLOB_SIZE; i++)
  {
    blob->data[i] = (uint8_t)(seed + (uint8_t)(i * 7U) + (uint8_t)(i >> 3));
  }

  blob->crc16 = CRC16_Calculate(blob->data, SPI_BLOB_SIZE);
}

void SPI_Blob_Init(SpiBlob_t *master_blob, SpiBlob_t *slave_blob)
{
  SPI_Blob_FillPattern(master_blob, 0x10U);
  SPI_Blob_FillPattern(slave_blob, 0xA0U);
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

  memcpy(dst, &blob->data[block_idx * SPI_BLOCK_SIZE], SPI_BLOCK_SIZE);
}

uint16_t SPI_RxAssembler_CalculateCrc(const SpiRxAssembler_t *assembler)
{
  return CRC16_Calculate(assembler->buffer, SPI_BLOB_SIZE);
}
