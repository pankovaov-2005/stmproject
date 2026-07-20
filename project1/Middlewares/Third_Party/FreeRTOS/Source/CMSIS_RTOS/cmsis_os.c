/**
 * @file cmsis_os.c
 * @brief ??????????? ?????????? CMSIS-RTOS v1 API ?????? FreeRTOS.
 */
#include "cmsis_os.h"

static int32_t prvMakeFreeRtosPriority(osPriority priority)
{
  int32_t fpriority = tskIDLE_PRIORITY;

  if (priority != osPriorityError)
  {
    fpriority += ((int32_t)priority - (int32_t)osPriorityIdle);
  }

  return fpriority;
}

osSemaphoreId osSemaphoreCreate(const osSemaphoreDef_t *semaphore_def, int32_t count)
{
  (void)semaphore_def;

  if (count == 1)
  {
    return xSemaphoreCreateBinary();
  }

  if (count <= 0)
  {
    SemaphoreHandle_t sem = xSemaphoreCreateBinary();
    if (sem != NULL)
    {
      (void)xSemaphoreTake(sem, 0);
    }
    return sem;
  }

  return xSemaphoreCreateCounting((UBaseType_t)count, (UBaseType_t)count);
}

osStatus osSemaphoreWait(osSemaphoreId semaphore_id, uint32_t millisec)
{
  TickType_t ticks;

  if (semaphore_id == NULL)
  {
    return osError;
  }

  ticks = (millisec == osWaitForever) ? portMAX_DELAY : pdMS_TO_TICKS(millisec);

  return (xSemaphoreTake(semaphore_id, ticks) == pdTRUE) ? osOK : osErrorTimeout;
}

osStatus osSemaphoreRelease(osSemaphoreId semaphore_id)
{
  if (semaphore_id == NULL)
  {
    return osError;
  }

  return (xSemaphoreGive(semaphore_id) == pdTRUE) ? osOK : osError;
}

osThreadId osThreadCreate(const osThreadDef_t *thread_def, void *argument)
{
  TaskHandle_t handle = NULL;

  if (thread_def == NULL)
  {
    return NULL;
  }

  if (xTaskCreate((TaskFunction_t)thread_def->pthread,
                  thread_def->name,
                  thread_def->stacksize,
                  argument,
                  prvMakeFreeRtosPriority(thread_def->priority),
                  &handle) != pdPASS)
  {
    return NULL;
  }

  return handle;
}

osStatus osDelay(uint32_t millisec)
{
  vTaskDelay(pdMS_TO_TICKS(millisec));
  return osOK;
}

osStatus osKernelStart(void)
{
  vTaskStartScheduler();
  return osError;
}
