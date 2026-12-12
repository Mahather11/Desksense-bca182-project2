#ifndef DESKSENSE_MOTION_TASK_H
#define DESKSENSE_MOTION_TASK_H

#include "hw_i2c2.h"
#include "i2c2_bus_mutex.h"

#define MOTION_TASK_PERIOD_MS 100U
#define MOTION_TASK_PRIORITY 4U
#define MOTION_TASK_STACK_WORDS 768U

typedef struct {
    I2c2BusMutex *mutex;
    HwI2c2Result startup_bus_error;
} MotionTaskConfig;

/* The startup owner passes the shared bus result before creating the task. */
void MotionTask_Run(void *argument);

#endif
