/**
 * @file spi_async.c
 * @brief DMA-обмен SPI: master управляет CS, slave постоянно «вооружён».
 */
#include "spi_async.h"
#include "main.h"
#include "string.h"

static SpiExchangeContext_t *s_ctx = NULL;

static void SPI_Async_CsAssert(SpiAsyncPort_t *port)
{
  if (port->cs_active)
  {
    HAL_GPIO_WritePin(port->cs_port, port->cs_pin, GPIO_PIN_RESET);
  }
}

static void SPI_Async_CsDeassert(SpiAsyncPort_t *port)
{
  if (port->cs_active)
  {
    HAL_GPIO_WritePin(port->cs_port, port->cs_pin, GPIO_PIN_SET);
  }
}

static void SPI_Async_SignalDoneFromIsr(SemaphoreHandle_t sem)
{
  BaseType_t higher_priority_woken = pdFALSE;

  if (sem != NULL)
  {
    xSemaphoreGiveFromISR(sem, &higher_priority_woken);
  }

  portYIELD_FROM_ISR(higher_priority_woken);
}

void SPI_Async_SemDrain(SemaphoreHandle_t sem)
{
  while (xSemaphoreTake(sem, 0) == pdTRUE)
  {
  }
}

void SPI_Async_Init(SpiExchangeContext_t *ctx,
                    SPI_HandleTypeDef *hspi_master,
                    SPI_HandleTypeDef *hspi_slave,
                    SemaphoreHandle_t sem_master_done,
                    SemaphoreHandle_t sem_slave_done,
                    SemaphoreHandle_t sem_slave_ready)
{
  s_ctx = ctx;

  ctx->master.hspi = hspi_master;
  ctx->master.cs_port = SPI1_CS_GPIO_Port;
  ctx->master.cs_pin = SPI1_CS_Pin;
  ctx->master.cs_active = true;
  ctx->master.done_sem = sem_master_done;
  ctx->master.tx_block_idx = 0U;

  ctx->slave.hspi = hspi_slave;
  ctx->slave.cs_port = NULL;
  ctx->slave.cs_pin = 0U;
  ctx->slave.cs_active = false;
  ctx->slave.done_sem = sem_slave_done;
  ctx->slave.tx_block_idx = 0U;

  ctx->slave_ready_sem = sem_slave_ready;
  ctx->master_done = false;
  ctx->slave_done = false;
  ctx->master_crc_ok = false;
  ctx->slave_crc_ok = false;

  SPI_Async_CsDeassert(&ctx->master);
}

void SPI_Async_PrepareMasterTx(SpiExchangeContext_t *ctx, const uint8_t *block_data,
                               uint16_t block_idx)
{
  memcpy(ctx->master.tx_buf, block_data, SPI_BLOCK_SIZE);
  ctx->master.tx_block_idx = block_idx;
}

void SPI_Async_PrepareSlaveTx(SpiExchangeContext_t *ctx, const uint8_t *block_data,
                              uint16_t block_idx)
{
  memcpy(ctx->slave.tx_buf, block_data, SPI_BLOCK_SIZE);
  ctx->slave.tx_block_idx = block_idx;
}

bool SPI_Async_MasterStartTransfer(SpiExchangeContext_t *ctx)
{
  SPI_Async_SemDrain(ctx->master.done_sem);

  SPI_Async_CsAssert(&ctx->master);

  if (HAL_SPI_TransmitReceive_DMA(ctx->master.hspi,
                                  ctx->master.tx_buf,
                                  ctx->master.rx_buf,
                                  SPI_BLOCK_SIZE) != HAL_OK)
  {
    SPI_Async_CsDeassert(&ctx->master);
    return false;
  }

  return true;
}

bool SPI_Async_SlaveArmTransfer(SpiExchangeContext_t *ctx)
{
  SPI_Async_SemDrain(ctx->slave.done_sem);

  if (HAL_SPI_TransmitReceive_DMA(ctx->slave.hspi,
                                  ctx->slave.tx_buf,
                                  ctx->slave.rx_buf,
                                  SPI_BLOCK_SIZE) != HAL_OK)
  {
    return false;
  }

  xSemaphoreGive(ctx->slave_ready_sem);
  return true;
}

void SPI_Async_OnTransferComplete(SPI_HandleTypeDef *hspi)
{
  if (s_ctx == NULL)
  {
    return;
  }

  if (hspi->Instance == SPI1)
  {
    SPI_Async_CsDeassert(&s_ctx->master);
    SPI_Async_SignalDoneFromIsr(s_ctx->master.done_sem);
  }
  else if (hspi->Instance == SPI2)
  {
    SPI_Async_SignalDoneFromIsr(s_ctx->slave.done_sem);
  }
}

void SPI_Async_OnTransferError(SPI_HandleTypeDef *hspi)
{
  SPI_Async_OnTransferComplete(hspi);
}
