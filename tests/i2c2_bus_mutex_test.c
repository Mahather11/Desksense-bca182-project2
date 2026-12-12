#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)

#include "i2c2_bus_mutex.h"

#include <stdio.h>
#include <stdlib.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

static unsigned checks;
static uint32_t tick;
static TaskHandle_t current;
static SemaphoreHandle_t mutex_handle;
static int take_result;
static int give_result;
static unsigned take_calls;
static unsigned give_calls;
static bool take_advances;
static int scheduler_state;
static I2c2BusMutex *give_handoff_mutex;
static bool give_handoff_was_owned;

void I2c2BusMutex_TestSetGiveHandoff(I2c2BusMutex *mutex);

#define CHECK(expr) do { \
    ++checks; \
    if (!(expr)) { \
        fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

TickType_t xTaskGetTickCount(void)
{
    return tick;
}

TaskHandle_t xTaskGetCurrentTaskHandle(void)
{
    return current;
}

int xTaskGetSchedulerState(void)
{
    return scheduler_state;
}

SemaphoreHandle_t xSemaphoreCreateMutex(void)
{
    static uint32_t handle;
    if (take_calls == 99U) {
        return NULL;
    }
    mutex_handle = &handle;
    return mutex_handle;
}

int xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t ticks)
{
    (void)semaphore;
    ++take_calls;
    if (take_advances) {
        tick += (uint32_t)ticks;
    }
    return take_result;
}

int xSemaphoreGive(SemaphoreHandle_t semaphore)
{
    (void)semaphore;
    ++give_calls;
    if (give_handoff_mutex != NULL) {
        I2c2BusMutex_IsOwnedByCurrentTask(give_handoff_mutex,
                                         &give_handoff_was_owned);
    }
    return give_result;
}

TaskHandle_t xSemaphoreGetMutexHolder(SemaphoreHandle_t semaphore)
{
    (void)semaphore;
    return current;
}

static void reset_mock(void)
{
    tick = 100U;
    current = (TaskHandle_t)(uintptr_t)0x2001U;
    mutex_handle = NULL;
    take_result = pdTRUE;
    give_result = pdTRUE;
    take_calls = 0U;
    give_calls = 0U;
    take_advances = true;
    scheduler_state = taskSCHEDULER_RUNNING;
}

static void successful_lifecycle(void)
{
    I2c2BusMutex mutex = {0};
    I2c2BusMutexStats stats;
    bool owned;

    reset_mock();
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_ALREADY_CREATED);
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_OK);
    tick = 175U;
    CHECK(I2c2BusMutex_IsOwnedByCurrentTask(&mutex, &owned) == I2C2_MUTEX_OK);
    CHECK(owned);
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);
    CHECK(give_calls == 1U);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.acquisition_count == 1U);
    CHECK(stats.release_count == 1U);
    CHECK(stats.wait_ticks_last == 50U);
    CHECK(stats.ownership_ticks_last == 25U);

    give_handoff_mutex = &mutex;
    give_handoff_was_owned = true;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_OK);
    give_handoff_was_owned = true;
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);
    CHECK(!give_handoff_was_owned);
    give_handoff_mutex = NULL;
}

static void allocation_timeout_and_release(void)
{
    I2c2BusMutex mutex = {0};
    I2c2BusMutexStats stats;

    reset_mock();
    take_calls = 99U;
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_NOT_CREATED);

    take_calls = 0U;
    mutex = (I2c2BusMutex){0};
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    take_result = pdFALSE;
    tick = 200U;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_TIMEOUT);
    tick = 250U;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_TIMEOUT);
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_NOT_ACQUIRED);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.timeout_count == 2U);
}

static void ownership_and_recursive(void)
{
    I2c2BusMutex mutex = {0};
    I2c2BusMutexStats stats;
    bool owned;

    reset_mock();
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_ALREADY_OWNED);
    CHECK(I2c2BusMutex_IsOwnedByCurrentTask(&mutex, &owned) == I2C2_MUTEX_OK);
    CHECK(owned);

    current = (TaskHandle_t)(uintptr_t)0x3002U;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_OWNER_MISMATCH);
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OWNER_MISMATCH);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.recursive_attempt_count == 1U);
    CHECK(stats.owner_mismatch_count == 2U);

    current = (TaskHandle_t)(uintptr_t)0x2001U;
    give_result = pdFALSE;
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_RELEASE_FAILED);
}

static void invalid_arguments_and_wrap(void)
{
    I2c2BusMutex mutex = {0};
    I2c2BusMutexStats stats;
    bool owned;

    CHECK(I2c2BusMutex_Create(NULL) == I2C2_MUTEX_INVALID_ARGUMENT);
    CHECK(I2c2BusMutex_Acquire(NULL, 50U) == I2C2_MUTEX_INVALID_ARGUMENT);
    CHECK(I2c2BusMutex_Release(NULL) == I2C2_MUTEX_INVALID_ARGUMENT);
    CHECK(I2c2BusMutex_GetStats(NULL, &stats) == I2C2_MUTEX_INVALID_ARGUMENT);
    CHECK(I2c2BusMutex_IsOwnedByCurrentTask(NULL, &owned) ==
          I2C2_MUTEX_INVALID_ARGUMENT);
    reset_mock();
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_Acquire(&mutex, UINT32_MAX) ==
          I2C2_MUTEX_INVALID_ARGUMENT);
    CHECK(I2c2BusMutex_Acquire(&mutex, 51U) ==
          I2C2_MUTEX_INVALID_ARGUMENT);
    scheduler_state = taskSCHEDULER_NOT_STARTED;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) ==
          I2C2_MUTEX_NOT_AVAILABLE);
    CHECK(I2c2BusMutex_Release(&mutex) ==
          I2C2_MUTEX_NOT_AVAILABLE);

    reset_mock();
    mutex = (I2c2BusMutex){0};
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_NOT_CREATED);
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    tick = UINT32_MAX - 5U;
    take_advances = false;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_OK);
    tick = 4U;
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.ownership_ticks_last == 10U);
    CHECK(stats.ownership_ticks_max == 10U);
}

int main(void)
{
    successful_lifecycle();
    allocation_timeout_and_release();
    ownership_and_recursive();
    invalid_arguments_and_wrap();
    printf("I2C2 bus mutex: %u checks passed\n", checks);
    return EXIT_SUCCESS;
}

#else
typedef int desksense_i2c2_bus_mutex_test_disabled_t;
#endif
