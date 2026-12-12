#ifndef DESKSENSE_OPTICAL_TASK_H
#define DESKSENSE_OPTICAL_TASK_H

#include "hw_i2c2.h"
#include "i2c2_bus_mutex.h"

#define OPTICAL_TASK_PERIOD_MS 1000U
#define OPTICAL_TASK_PRIORITY 3U
#define OPTICAL_TASK_STACK_WORDS 512U

typedef struct {
    I2c2BusMutex *mutex;
    HwI2c2Result startup_bus_error;
} OpticalTaskConfig;

/* The startup owner sets the configuration before creating the task. */
void OpticalTask_Run(void *argument);

#endif
