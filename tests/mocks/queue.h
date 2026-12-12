#ifndef DESKSENSE_TEST_QUEUE_H
#define DESKSENSE_TEST_QUEUE_H

#include "FreeRTOS.h"

typedef void *QueueHandle_t;
typedef unsigned UBaseType_t;

QueueHandle_t xQueueCreate(UBaseType_t length, UBaseType_t item_size);
void vQueueDelete(QueueHandle_t queue);
int xQueueOverwrite(QueueHandle_t queue, const void *value);
int xQueuePeek(QueueHandle_t queue, void *value, TickType_t ticks);

#endif
