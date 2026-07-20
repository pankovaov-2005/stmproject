/**
 * @file spi_async.h
 * @brief Асинхронный SPI full-duplex через HAL DMA и синхронизация FreeRTOS.
 */
#ifndef SPI_ASYNC_H
#define SPI_ASYNC_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f4xx_hal.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "spi_config.h"

typedef struct
{
  SPI_HandleTypeDef *hspi;
  GPIO_TypeDef *cs_port;
  uint16_t cs_pin;
  bool cs_active;
  uint8_t tx_buf[SPI_BLOCK_SIZE];
  uint8_t rx_buf[SPI_BLOCK_SIZE];
  SemaphoreHandle_t done_sem;
  volatile uint16_t tx_block_idx;
} SpiAsyncPort_t;

typedef struct
{
  SpiAsyncPort_t master;
  SpiAsyncPort_t slave;
  SemaphoreHandle_t slave_ready_sem;
  volatile bool master_done;
  volatile bool slave_done;
  volatile bool master_crc_ok;
  volatile bool slave_crc_ok;
} SpiExchangeContext_t;

void SPI_Async_Init(SpiExchangeContext_t *ctx,
                    SPI_HandleTypeDef *hspi_master,
                    SPI_HandleTypeDef *hspi_slave,
                    SemaphoreHandle_t sem_master_done,
                    SemaphoreHandle_t sem_slave_done,
                    SemaphoreHandle_t sem_slave_ready);
void SPI_Async_OnTransferComplete(SPI_HandleTypeDef *hspi);
void SPI_Async_OnTransferError(SPI_HandleTypeDef *hspi);
bool SPI_Async_MasterStartTransfer(SpiExchangeContext_t *ctx);
bool SPI_Async_SlaveArmTransfer(SpiExchangeContext_t *ctx);
void SPI_Async_PrepareMasterTx(SpiExchangeContext_t *ctx, const uint8_t *block_data,
                               uint16_t block_idx);
void SPI_Async_PrepareSlaveTx(SpiExchangeContext_t *ctx, const uint8_t *block_data,
                              uint16_t block_idx);
void SPI_Async_SemDrain(SemaphoreHandle_t sem);

#endif /* SPI_ASYNC_H */
