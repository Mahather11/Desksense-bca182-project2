#ifndef DESKSENSE_TEST_TASK_H
#define DESKSENSE_TEST_TASK_H

#include "FreeRTOS.h"

void vTaskDelay(TickType_t ticks);
void vTaskDelayUntil(TickType_t *last_wake, TickType_t period);

#define taskSCHEDULER_NOT_STARTED 0
#define taskSCHEDULER_RUNNING 1
#define taskSCHEDULER_SUSPENDED 2

void Fake_EnterTaskCritical(void);
void Fake_ExitTaskCritical(void);
#define taskENTER_CRITICAL() Fake_EnterTaskCritical()
#define taskEXIT_CRITICAL() Fake_ExitTaskCritical()

#endif
