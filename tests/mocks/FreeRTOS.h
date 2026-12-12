#ifndef DESKSENSE_TEST_FREERTOS_H
#define DESKSENSE_TEST_FREERTOS_H

#include <stdint.h>

typedef void *TaskHandle_t;
typedef void *SemaphoreHandle_t;
typedef uint32_t TickType_t;

#ifndef pdTRUE
#define pdTRUE 1
#endif
#ifndef pdFALSE
#define pdFALSE 0
#endif
#ifndef pdPASS
#define pdPASS 1
#endif

TickType_t xTaskGetTickCount(void);
TaskHandle_t xTaskGetCurrentTaskHandle(void);
int xTaskGetSchedulerState(void);

#endif
