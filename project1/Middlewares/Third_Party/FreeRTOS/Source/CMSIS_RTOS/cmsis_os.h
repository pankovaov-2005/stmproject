/**
 * @file cmsis_os.h
 * @brief ??????????? ??????? CMSIS-RTOS v1 ??? FreeRTOS (??? CubeMX-???????).
 */
#ifndef CMSIS_OS_H
#define CMSIS_OS_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
  osPriorityIdle          = -3,
  osPriorityLow           = -2,
  osPriorityBelowNormal   = -1,
  osPriorityNormal        =  0,
  osPriorityAboveNormal   = +1,
  osPriorityHigh          = +2,
  osPriorityRealtime      = +3,
  osPriorityError         = 0x84
} osPriority;

typedef enum
{
  osOK       = 0,
  osEventSignal = 0x08,
  osError    = 0xFF,
  osErrorTimeout = 0xFF
} osStatus;

typedef SemaphoreHandle_t osSemaphoreId;
typedef TaskHandle_t osThreadId;

typedef struct
{
  const char *name;
} osSemaphoreDef_t;

typedef struct
{
  const char *name;
  void (*pthread)(void const *argument);
  osPriority priority;
  uint32_t instances;
  uint32_t stacksize;
} osThreadDef_t;

#define osSemaphoreDef(name) \
  static const osSemaphoreDef_t os_semaphore_def_##name = { #name }

#define osSemaphore(name) (&os_semaphore_def_##name)

#define osThreadDef(name, thread, priority, instances, stacksz) \
  static const osThreadDef_t os_thread_def_##name = { #name, (thread), (priority), (instances), (stacksz) }

#define osThread(name) (&os_thread_def_##name)

#define osWaitForever 0xFFFFFFFFU

osSemaphoreId osSemaphoreCreate(const osSemaphoreDef_t *semaphore_def, int32_t count);
osStatus osSemaphoreWait(osSemaphoreId semaphore_id, uint32_t millisec);
osStatus osSemaphoreRelease(osSemaphoreId semaphore_id);

osThreadId osThreadCreate(const osThreadDef_t *thread_def, void *argument);
osStatus osDelay(uint32_t millisec);
osStatus osKernelStart(void);

#ifdef __cplusplus
}
#endif

#endif /* CMSIS_OS_H */
