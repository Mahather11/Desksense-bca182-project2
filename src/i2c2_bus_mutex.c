#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)

#include "i2c2_bus_mutex.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#if defined(__ARM_ARCH)
#include "stm32f4xx_hal.h"
#endif

static uint32_t elapsed_ticks(uint32_t now, uint32_t then)
{
    return (uint32_t)(now - then);
}

static bool task_context_available(void)
{
#if defined(__ARM_ARCH)
    if (__get_IPSR() != 0U) {
        return false;
    }
#endif
    return xTaskGetSchedulerState() == taskSCHEDULER_RUNNING ||
           xTaskGetSchedulerState() == taskSCHEDULER_SUSPENDED;
}

static bool interrupt_context_available(void)
{
#if defined(__ARM_ARCH)
    return __get_IPSR() == 0U;
#else
    return true;
#endif
}

I2c2BusMutexResult I2c2BusMutex_Create(I2c2BusMutex *mutex)
{
    if (mutex == NULL) {
        return I2C2_MUTEX_INVALID_ARGUMENT;
    }
    if (!interrupt_context_available()) {
        return I2C2_MUTEX_NOT_AVAILABLE;
    }

    taskENTER_CRITICAL();
    if (mutex->created || mutex->handle != NULL) {
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_ALREADY_CREATED;
    }
    {
        void *handle = (void *)xSemaphoreCreateMutex();
        if (handle == NULL) {
            taskEXIT_CRITICAL();
            return I2C2_MUTEX_NOT_CREATED;
        }
        *mutex = (I2c2BusMutex){0};
        mutex->handle = handle;
        mutex->created = true;
    }
    taskEXIT_CRITICAL();
    if (!mutex->created) {
        return I2C2_MUTEX_NOT_CREATED;
    }
    return I2C2_MUTEX_OK;
}

I2c2BusMutexResult I2c2BusMutex_Acquire(I2c2BusMutex *mutex,
                                        uint32_t timeout_ticks)
{
    TickType_t wait_start;
    TickType_t wait_ticks;
    TaskHandle_t current;

    if (mutex == NULL) {
        return I2C2_MUTEX_INVALID_ARGUMENT;
    }
    if (timeout_ticks > I2C2_MUTEX_ACQUIRE_TIMEOUT_MS) {
        return I2C2_MUTEX_INVALID_ARGUMENT;
    }

    taskENTER_CRITICAL();
    if (!mutex->created || mutex->handle == NULL) {
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_NOT_CREATED;
    }
    if (!task_context_available()) {
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_NOT_AVAILABLE;
    }
    current = xTaskGetCurrentTaskHandle();
    if (mutex->acquired) {
        if (mutex->owner == (void *)current) {
            ++mutex->stats.recursive_attempt_count;
            taskEXIT_CRITICAL();
            return I2C2_MUTEX_ALREADY_OWNED;
        }
        ++mutex->stats.owner_mismatch_count;
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_OWNER_MISMATCH;
    }
    taskEXIT_CRITICAL();

    wait_start = xTaskGetTickCount();
    if (xSemaphoreTake((SemaphoreHandle_t)mutex->handle,
                       (TickType_t)timeout_ticks) != pdTRUE) {
        wait_ticks = elapsed_ticks((uint32_t)xTaskGetTickCount(),
                                   (uint32_t)wait_start);
        taskENTER_CRITICAL();
        ++mutex->stats.timeout_count;
        mutex->stats.wait_ticks_last = wait_ticks;
        if (wait_ticks > mutex->stats.wait_ticks_max) {
            mutex->stats.wait_ticks_max = wait_ticks;
        }
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_TIMEOUT;
    }

    wait_ticks = elapsed_ticks((uint32_t)xTaskGetTickCount(),
                               (uint32_t)wait_start);
    taskENTER_CRITICAL();
    mutex->acquired = true;
    mutex->owner = (void *)current;
    mutex->owned_since_tick = (uint32_t)xTaskGetTickCount();
    mutex->stats.wait_ticks_last = wait_ticks;
    if (wait_ticks > mutex->stats.wait_ticks_max) {
        mutex->stats.wait_ticks_max = wait_ticks;
    }
    ++mutex->stats.acquisition_count;
    taskEXIT_CRITICAL();
    return I2C2_MUTEX_OK;
}

I2c2BusMutexResult I2c2BusMutex_Release(I2c2BusMutex *mutex)
{
    TickType_t now;
    uint32_t held;

    if (mutex == NULL) {
        return I2C2_MUTEX_INVALID_ARGUMENT;
    }

    taskENTER_CRITICAL();
    if (!mutex->created || mutex->handle == NULL) {
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_NOT_CREATED;
    }
    if (!task_context_available()) {
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_NOT_AVAILABLE;
    }
    if (!mutex->acquired) {
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_NOT_ACQUIRED;
    }
    if (mutex->owner != (void *)xTaskGetCurrentTaskHandle()) {
        ++mutex->stats.owner_mismatch_count;
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_OWNER_MISMATCH;
    }

    now = xTaskGetTickCount();
    held = elapsed_ticks((uint32_t)now, mutex->owned_since_tick);
    mutex->stats.ownership_ticks_last = held;
    if (held > mutex->stats.ownership_ticks_max) {
        mutex->stats.ownership_ticks_max = held;
    }

    /* Clear wrapper ownership before Give can release the kernel mutex and
     * potentially unblock/preempt a higher-priority waiter. */
    mutex->acquired = false;
    mutex->owner = NULL;
    mutex->owned_since_tick = 0U;
    taskEXIT_CRITICAL();

    if (xSemaphoreGive((SemaphoreHandle_t)mutex->handle) != pdTRUE) {
        taskENTER_CRITICAL();
        mutex->acquired = true;
        mutex->owner = (void *)xTaskGetCurrentTaskHandle();
        mutex->owned_since_tick = (uint32_t)now - held;
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_RELEASE_FAILED;
    }

    taskENTER_CRITICAL();
    ++mutex->stats.release_count;
    taskEXIT_CRITICAL();
    return I2C2_MUTEX_OK;
}

I2c2BusMutexResult I2c2BusMutex_GetStats(I2c2BusMutex *mutex,
                                         I2c2BusMutexStats *stats)
{
    if (mutex == NULL || stats == NULL) {
        return I2C2_MUTEX_INVALID_ARGUMENT;
    }
    if (!task_context_available()) {
        return I2C2_MUTEX_NOT_AVAILABLE;
    }

    taskENTER_CRITICAL();
    if (!mutex->created) {
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_NOT_CREATED;
    }
    *stats = mutex->stats;
    taskEXIT_CRITICAL();
    return I2C2_MUTEX_OK;
}

I2c2BusMutexResult I2c2BusMutex_IsOwnedByCurrentTask(
    I2c2BusMutex *mutex, bool *owned)
{
    if (mutex == NULL || owned == NULL) {
        return I2C2_MUTEX_INVALID_ARGUMENT;
    }
    if (!task_context_available()) {
        return I2C2_MUTEX_NOT_AVAILABLE;
    }

    taskENTER_CRITICAL();
    if (!mutex->created) {
        taskEXIT_CRITICAL();
        return I2C2_MUTEX_NOT_CREATED;
    }
    *owned = mutex->acquired &&
             mutex->owner == (void *)xTaskGetCurrentTaskHandle();
    taskEXIT_CRITICAL();
    return I2C2_MUTEX_OK;
}

#else
typedef int desksense_i2c2_bus_mutex_disabled_t;
#endif
