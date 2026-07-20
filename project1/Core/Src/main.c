/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "crc16.h"
#include "spi_blob.h"
#include "spi_async.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
CRC_HandleTypeDef hcrc;

SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi2;
DMA_HandleTypeDef hdma_spi1_rx;
DMA_HandleTypeDef hdma_spi1_tx;
DMA_HandleTypeDef hdma_spi2_rx;
DMA_HandleTypeDef hdma_spi2_tx;

osThreadId defaultTaskHandle;
osThreadId MasterTaskHandle;
osThreadId SlaveTaskHandle;
osSemaphoreId semSpi1DoneHandle;
osSemaphoreId semSpi2DoneHandle;
osSemaphoreId semSlaveReadyHandle;
/* USER CODE BEGIN PV */
static SpiBlob_t s_master_blob;
static SpiBlob_t s_slave_blob;
static SpiRxAssembler_t s_master_rx;
static SpiRxAssembler_t s_slave_rx;
static SpiExchangeContext_t s_spi_ctx;
static uint8_t s_master_tx_block[SPI_BLOCK_SIZE];
static uint8_t s_slave_tx_block[SPI_BLOCK_SIZE];

volatile SpiExchangeResult_t g_spi_result;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_CRC_Init(void);
static void MX_SPI1_Init(void);
static void MX_SPI2_Init(void);
void StartDefaultTask(void const * argument);
void StartMasterTask(void const * argument);
void StartSlaveTask(void const * argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_CRC_Init();
  MX_SPI1_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */
  SPI_Blob_Init(&s_master_blob, &s_slave_blob);
  SPI_RxAssembler_Init(&s_master_rx);
  SPI_RxAssembler_Init(&s_slave_rx);

  g_spi_result.master_blob_crc = s_master_blob.crc16;
  g_spi_result.slave_blob_crc = s_slave_blob.crc16;
  g_spi_result.master_tx_complete = false;
  g_spi_result.slave_tx_complete = false;
  g_spi_result.master_rx_complete = false;
  g_spi_result.slave_rx_complete = false;
  g_spi_result.master_crc_match = false;
  g_spi_result.slave_crc_match = false;
  /* USER CODE END 2 */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* definition and creation of semSpi1Done */
  osSemaphoreDef(semSpi1Done);
  semSpi1DoneHandle = osSemaphoreCreate(osSemaphore(semSpi1Done), 1);

  /* definition and creation of semSpi2Done */
  osSemaphoreDef(semSpi2Done);
  semSpi2DoneHandle = osSemaphoreCreate(osSemaphore(semSpi2Done), 1);

  /* definition and creation of semSlaveReady */
  osSemaphoreDef(semSlaveReady);
  semSlaveReadyHandle = osSemaphoreCreate(osSemaphore(semSlaveReady), 1);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  SPI_Async_Init(&s_spi_ctx, &hspi1, &hspi2,
                 (SemaphoreHandle_t)semSpi1DoneHandle,
                 (SemaphoreHandle_t)semSpi2DoneHandle,
                 (SemaphoreHandle_t)semSlaveReadyHandle);
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of defaultTask */
  osThreadDef(defaultTask, StartDefaultTask, osPriorityNormal, 0, 128);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* definition and creation of MasterTask */
  osThreadDef(MasterTask, StartMasterTask, osPriorityNormal, 0, 512);
  MasterTaskHandle = osThreadCreate(osThread(MasterTask), NULL);

  /* definition and creation of SlaveTask */
  osThreadDef(SlaveTask, StartSlaveTask, osPriorityNormal, 0, 512);
  SlaveTaskHandle = osThreadCreate(osThread(SlaveTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief CRC Initialization Function
  * @param None
  * @retval None
  */
static void MX_CRC_Init(void)
{

  /* USER CODE BEGIN CRC_Init 0 */

  /* USER CODE END CRC_Init 0 */

  /* USER CODE BEGIN CRC_Init 1 */

  /* USER CODE END CRC_Init 1 */
  hcrc.Instance = CRC;
  if (HAL_CRC_Init(&hcrc) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CRC_Init 2 */

  /* USER CODE END CRC_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_SLAVE;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_HARD_INPUT;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream3_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream3_IRQn);
  /* DMA1_Stream4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);
  /* DMA2_Stream3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream3_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream3_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : SPI1_CS_Pin */
  GPIO_InitStruct.Pin = SPI1_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(SPI1_CS_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/**
 * @brief Вызывается HAL по завершении DMA full-duplex обмена.
 */
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
  SPI_Async_OnTransferComplete(hspi);
}

/**
 * @brief Вызывается HAL при ошибке SPI/DMA.
 */
void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)
{
  SPI_Async_OnTransferError(hspi);
}

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void const * argument)
{
  /* USER CODE BEGIN 5 */
  for (;;)
  {
    /* После обмена обе стороны выставляют флаги — здесь можно повесить breakpoint. */
    osDelay(500);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartMasterTask */
/**
* @brief Function implementing the MasterTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartMasterTask */
void StartMasterTask(void const * argument)
{
  /* USER CODE BEGIN StartMasterTask */
  TickType_t last_wake = xTaskGetTickCount();
  uint16_t tx_block = 0U;

  /*
   * Алгоритм Master (5 Гц):
   * 1. Ждём, пока Slave вооружит DMA (semSlaveReady).
   * 2. Берём очередной 64-байтный блок из master-блоба.
   * 3. CS↓ → HAL_SPI_TransmitReceive_DMA → ждём semSpi1Done.
   * 4. Кладём принятый блок slave в сборщик по индексу slave.tx_block_idx.
   * 5. Продолжаем, пока не отправим 160 блоков И не примем 160 блоков slave.
   */
  for (;;)
  {
    if (g_spi_result.master_tx_complete && g_spi_result.master_rx_complete)
    {
      osDelay(1000);
      continue;
    }

    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SPI_MASTER_PERIOD_MS));

    if (osSemaphoreWait(semSlaveReadyHandle, SPI_DMA_TIMEOUT_MS) != osOK)
    {
      continue;
    }

    if (tx_block < SPI_BLOCK_COUNT)
    {
      SPI_Blob_CopyBlock(&s_master_blob, tx_block, s_master_tx_block);
    }
    else
    {
      memset(s_master_tx_block, 0, SPI_BLOCK_SIZE);
    }

    SPI_Async_PrepareMasterTx(&s_spi_ctx, s_master_tx_block, tx_block);

    if (!SPI_Async_MasterStartTransfer(&s_spi_ctx))
    {
      continue;
    }

    if (osSemaphoreWait(semSpi1DoneHandle, SPI_DMA_TIMEOUT_MS) != osOK)
    {
      continue;
    }

    SPI_RxAssembler_StoreBlock(&s_master_rx, s_spi_ctx.slave.tx_block_idx, s_spi_ctx.master.rx_buf);
    if (tx_block < SPI_BLOCK_COUNT)
    {
      tx_block++;
    }

    if (tx_block >= SPI_BLOCK_COUNT)
    {
      g_spi_result.master_tx_complete = true;
    }

    if (SPI_RxAssembler_IsComplete(&s_master_rx))
    {
      g_spi_result.master_rx_complete = true;
      g_spi_result.master_rx_crc = SPI_RxAssembler_CalculateCrc(&s_master_rx);
      g_spi_result.master_crc_match =
          (g_spi_result.master_rx_crc == g_spi_result.slave_blob_crc);
    }

    if (g_spi_result.master_tx_complete && g_spi_result.master_rx_complete)
    {
      s_spi_ctx.master_crc_ok = g_spi_result.master_crc_match;
    }
  }
  /* USER CODE END StartMasterTask */
}

/* USER CODE BEGIN Header_StartSlaveTask */
/**
* @brief Function implementing the SlaveTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartSlaveTask */
void StartSlaveTask(void const * argument)
{
  /* USER CODE BEGIN StartSlaveTask */
  TickType_t last_advance = xTaskGetTickCount();
  uint16_t tx_block = 0U;

  /*
   * Алгоритм Slave (3 Гц на смену блока):
   * 1. Вооружаем DMA заранее — slave должен быть готов до тактов master.
   * 2. После каждого обмена сохраняем блок master по master.tx_block_idx.
   * 3. Каждые 333 мс продвигаем tx_block (новый блок slave-блоба).
   * 4. Снова вооружаем DMA и отдаём semSlaveReady.
   * 5. По приёму 160 блоков считаем CRC и сравниваем с CRC master-блоба.
   */
  SPI_Blob_CopyBlock(&s_slave_blob, tx_block, s_slave_tx_block);
  SPI_Async_PrepareSlaveTx(&s_spi_ctx, s_slave_tx_block, tx_block);

  if (!SPI_Async_SlaveArmTransfer(&s_spi_ctx))
  {
    Error_Handler();
  }

  for (;;)
  {
    if (osSemaphoreWait(semSpi2DoneHandle, osWaitForever) != osOK)
    {
      continue;
    }

    SPI_RxAssembler_StoreBlock(&s_slave_rx, s_spi_ctx.master.tx_block_idx, s_spi_ctx.slave.rx_buf);
    if (SPI_RxAssembler_IsComplete(&s_slave_rx))
    {
      g_spi_result.slave_rx_complete = true;
      g_spi_result.slave_rx_crc = SPI_RxAssembler_CalculateCrc(&s_slave_rx);
      g_spi_result.slave_crc_match =
          (g_spi_result.slave_rx_crc == g_spi_result.master_blob_crc);
      s_spi_ctx.slave_crc_ok = g_spi_result.slave_crc_match;
    }

    if ((xTaskGetTickCount() - last_advance) >= pdMS_TO_TICKS(SPI_SLAVE_PERIOD_MS))
    {
      last_advance = xTaskGetTickCount();

      if (tx_block < SPI_BLOCK_COUNT)
      {
        tx_block++;
      }

      if (tx_block >= SPI_BLOCK_COUNT)
      {
        g_spi_result.slave_tx_complete = true;
      }
    }

    if (tx_block < SPI_BLOCK_COUNT)
    {
      SPI_Blob_CopyBlock(&s_slave_blob, tx_block, s_slave_tx_block);
    }
    else
    {
      memset(s_slave_tx_block, 0, SPI_BLOCK_SIZE);
    }

    SPI_Async_PrepareSlaveTx(&s_spi_ctx, s_slave_tx_block,
                             (tx_block < SPI_BLOCK_COUNT) ? tx_block : (SPI_BLOCK_COUNT - 1U));

    if (!SPI_Async_SlaveArmTransfer(&s_spi_ctx))
    {
      Error_Handler();
    }
  }
  /* USER CODE END StartSlaveTask */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM10 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM10)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
