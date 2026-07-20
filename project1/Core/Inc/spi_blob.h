/**
 * @file spi_blob.h
 * @brief Исходные блобы, сборка принятого блоба и проверка CRC16.
 */
#ifndef SPI_BLOB_H
#define SPI_BLOB_H

#include <stdint.h>
#include <stdbool.h>
#include "spi_config.h"

typedef struct
{
  uint8_t data[SPI_BLOB_SIZE];
  uint16_t crc16;
} SpiBlob_t;

typedef struct
{
  uint8_t buffer[SPI_BLOB_SIZE];
  uint8_t received[SPI_BLOCK_COUNT]; /**< Флаги: блок с данным индексом уже принят. */
  uint16_t received_count;
} SpiRxAssembler_t;

void SPI_Blob_Init(SpiBlob_t *master_blob, SpiBlob_t *slave_blob);
void SPI_RxAssembler_Init(SpiRxAssembler_t *assembler);
void SPI_RxAssembler_StoreBlock(SpiRxAssembler_t *assembler, uint16_t block_idx,
                                const uint8_t *block_data);
bool SPI_RxAssembler_IsComplete(const SpiRxAssembler_t *assembler);
void SPI_Blob_CopyBlock(const SpiBlob_t *blob, uint16_t block_idx, uint8_t *dst);
uint16_t SPI_RxAssembler_CalculateCrc(const SpiRxAssembler_t *assembler);

#endif /* SPI_BLOB_H */
