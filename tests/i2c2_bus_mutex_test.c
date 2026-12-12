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
static const TaskHandle_t task_a = (TaskHandle_t)(uintptr_t)0x2001U;
static const TaskHandle_t task_b = (TaskHandle_t)(uintptr_t)0x3002U;
static SemaphoreHandle_t mutex_handle;
static TaskHandle_t kernel_owner;
static bool fail_create, fail_take, fail_give;
static unsigned take_calls, give_calls, critical_depth;
static TickType_t last_take_timeout;
static int scheduler_state;
static uint32_t exception_number;
static I2c2BusMutex *release_while_waiting;
static TickType_t release_delay;
static I2c2BusMutex *take_during_give;
static I2c2BusMutex *observe_give;
static bool give_handoff_was_owned;

#define CHECK(expr) do { \
    ++checks; \
    if (!(expr)) { \
        fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

void Fake_EnterTaskCritical(void)
{
    CHECK(exception_number == 0U);
    ++critical_depth;
}

void Fake_ExitTaskCritical(void)
{
    CHECK(critical_depth != 0U);
    --critical_depth;
}

uint32_t __get_IPSR(void)
{
    return exception_number;
}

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
    CHECK(exception_number == 0U);
    if (fail_create) {
        return NULL;
    }
    mutex_handle = &handle;
    kernel_owner = NULL;
    return mutex_handle;
}

int xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t ticks)
{
    CHECK(semaphore == mutex_handle && current != NULL);
    CHECK(critical_depth == 0U && exception_number == 0U);
    CHECK(scheduler_state == taskSCHEDULER_RUNNING ||
          (scheduler_state == taskSCHEDULER_SUSPENDED && ticks == 0U));
    ++take_calls;
    last_take_timeout = ticks;

    if (kernel_owner != NULL && release_while_waiting != NULL &&
        ticks != 0U && release_delay < ticks) {
        I2c2BusMutex *mutex = release_while_waiting;
        TaskHandle_t waiter = current;
        release_while_waiting = NULL;
        CHECK(kernel_owner != waiter && mutex->owner == kernel_owner);
        tick += release_delay;
        current = kernel_owner;
        CHECK(I2c2BusMutex_Release(mutex) == I2C2_MUTEX_OK);
        current = waiter;
    }
    if (kernel_owner != NULL || fail_take) {
        tick += ticks;
        return pdFALSE;
    }
    kernel_owner = current;
    return pdTRUE;
}

int xSemaphoreGive(SemaphoreHandle_t semaphore)
{
    CHECK(semaphore == mutex_handle && current == kernel_owner);
    CHECK(critical_depth == 0U && exception_number == 0U);
    ++give_calls;
    if (fail_give) {
        return pdFALSE;
    }
    kernel_owner = NULL;
    if (observe_give != NULL) {
        CHECK(I2c2BusMutex_IsOwnedByCurrentTask(observe_give, &give_handoff_was_owned)
              == I2C2_MUTEX_OK);
    }
    if (take_during_give != NULL) {
        I2c2BusMutex *mutex = take_during_give;
        TaskHandle_t giver = current;
        take_during_give = NULL;
        current = task_b;
        CHECK(I2c2BusMutex_Acquire(mutex, 0U) == I2C2_MUTEX_OK);
        current = giver;
    }
    return pdTRUE;
}

static void reset_mock(void)
{
    CHECK(critical_depth == 0U);
    tick = 100U;
    current = task_a;
    mutex_handle = NULL;
    kernel_owner = NULL;
    fail_create = false;
    fail_take = false;
    fail_give = false;
    take_calls = 0U;
    give_calls = 0U;
    last_take_timeout = 0U;
    scheduler_state = taskSCHEDULER_RUNNING;
    exception_number = 0U;
    release_while_waiting = NULL;
    release_delay = 0U;
    take_during_give = NULL;
    observe_give = NULL;
    give_handoff_was_owned = false;
}

static void successful_lifecycle(void)
{
    I2c2BusMutex mutex = {0};
    I2c2BusMutexStats stats;
    bool owned;

    reset_mock();
    scheduler_state = taskSCHEDULER_NOT_STARTED;
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_ALREADY_CREATED);
    scheduler_state = taskSCHEDULER_RUNNING;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_OK);
    CHECK(last_take_timeout == 50U && tick == 100U && kernel_owner == task_a);
    tick = 125U;
    CHECK(I2c2BusMutex_IsOwnedByCurrentTask(&mutex, &owned) == I2C2_MUTEX_OK);
    CHECK(owned);
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);
    CHECK(give_calls == 1U);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.acquisition_count == 1U);
    CHECK(stats.release_count == 1U);
    CHECK(stats.wait_ticks_last == 0U);
    CHECK(stats.ownership_ticks_last == 25U);

    observe_give = &mutex;
    give_handoff_was_owned = true;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);
    CHECK(!give_handoff_was_owned);
    observe_give = NULL;
}

static void allocation_timeout_and_release(void)
{
    I2c2BusMutex mutex = {0};
    I2c2BusMutexStats stats;

    reset_mock();
    fail_create = true;
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_NOT_CREATED);

    fail_create = false;
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    fail_take = true;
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
    CHECK(take_calls == 1U);
    CHECK(I2c2BusMutex_IsOwnedByCurrentTask(&mutex, &owned) == I2C2_MUTEX_OK);
    CHECK(owned);

    current = task_b;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_TIMEOUT);
    CHECK(take_calls == 2U && last_take_timeout == 50U);
    CHECK(mutex.acquired && mutex.owner == task_a && mutex.owned_since_tick == 100U);
    CHECK(kernel_owner == task_a && tick == 150U);
    CHECK(I2c2BusMutex_Acquire(&mutex, 0U) == I2C2_MUTEX_TIMEOUT);
    CHECK(take_calls == 3U && last_take_timeout == 0U && tick == 150U);
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OWNER_MISMATCH);
    CHECK(give_calls == 0U);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.recursive_attempt_count == 1U);
    CHECK(stats.owner_mismatch_count == 1U);
    CHECK(stats.acquisition_count == 1U && stats.timeout_count == 2U);
    CHECK(stats.wait_ticks_last == 0U && stats.wait_ticks_max == 50U);

    current = task_a;
    fail_give = true;
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_RELEASE_FAILED);
    CHECK(kernel_owner == task_a && mutex.acquired && mutex.owner == task_a);
    CHECK(mutex.owned_since_tick == 100U);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.release_count == 0U);
    fail_give = false;
    tick = 155U;
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.release_count == 1U && stats.ownership_ticks_last == 55U);
}

static void wait_then_acquire(void)
{
    I2c2BusMutex mutex = {0};
    I2c2BusMutexStats stats;

    reset_mock();
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    tick = UINT32_MAX - 10U;
    CHECK(I2c2BusMutex_Acquire(&mutex, 0U) == I2C2_MUTEX_OK);
    tick = UINT32_MAX - 3U;
    release_while_waiting = &mutex;
    release_delay = 15U;
    current = task_b;
    CHECK(I2c2BusMutex_Acquire(&mutex, 25U) == I2C2_MUTEX_OK);
    CHECK(take_calls == 2U && give_calls == 1U && last_take_timeout == 25U);
    CHECK(kernel_owner == task_b && mutex.owner == task_b && mutex.acquired);
    CHECK(tick == 11U && mutex.owned_since_tick == 11U);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.wait_ticks_last == 15U && stats.wait_ticks_max == 15U);
    CHECK(stats.ownership_ticks_last == 22U && stats.ownership_ticks_max == 22U);
    CHECK(stats.acquisition_count == 2U && stats.release_count == 1U);
    CHECK(stats.timeout_count == 0U && stats.owner_mismatch_count == 0U);
    tick = 20U;
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.release_count == 2U && stats.ownership_ticks_last == 9U &&
          stats.ownership_ticks_max == 22U);
}

static void release_preemption(void)
{
    I2c2BusMutex mutex = {0};
    I2c2BusMutexStats stats;
    bool owned;

    reset_mock();
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_Acquire(&mutex, 0U) == I2C2_MUTEX_OK);
    tick = 130U;
    take_during_give = &mutex;
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);
    CHECK(mutex.acquired && mutex.owner == task_b && kernel_owner == task_b);
    CHECK(mutex.owned_since_tick == 130U);
    CHECK(I2c2BusMutex_IsOwnedByCurrentTask(&mutex, &owned) == I2C2_MUTEX_OK && !owned);
    current = task_b;
    CHECK(I2c2BusMutex_IsOwnedByCurrentTask(&mutex, &owned) == I2C2_MUTEX_OK && owned);
    tick = 135U;
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);
    CHECK(kernel_owner == NULL && !mutex.acquired);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.acquisition_count == 2U && stats.release_count == 2U);
    CHECK(stats.ownership_ticks_last == 5U && stats.ownership_ticks_max == 30U);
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
    CHECK(I2c2BusMutex_Acquire(&mutex, UINT32_MAX) == I2C2_MUTEX_INVALID_ARGUMENT);
    CHECK(I2c2BusMutex_Acquire(&mutex, 51U) == I2C2_MUTEX_INVALID_ARGUMENT);
    scheduler_state = taskSCHEDULER_NOT_STARTED;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_NOT_AVAILABLE);
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_NOT_AVAILABLE);
    CHECK(take_calls == 0U && give_calls == 0U);

    reset_mock();
    mutex = (I2c2BusMutex){0};
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_NOT_CREATED);
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    tick = UINT32_MAX - 5U;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_OK);
    tick = 4U;
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_OK);
    CHECK(stats.ownership_ticks_last == 10U);
    CHECK(stats.ownership_ticks_max == 10U);
}

static void scheduler_and_isr_context(void)
{
    I2c2BusMutex mutex = {0};

    reset_mock();
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_OK);
    scheduler_state = taskSCHEDULER_SUSPENDED;
    CHECK(I2c2BusMutex_Acquire(&mutex, 50U) == I2C2_MUTEX_NOT_AVAILABLE);
    CHECK(take_calls == 0U);
    CHECK(I2c2BusMutex_Acquire(&mutex, 0U) == I2C2_MUTEX_OK);
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_OK);

#if defined(__ARM_ARCH)
    I2c2BusMutexStats stats;
    bool owned;
    scheduler_state = taskSCHEDULER_RUNNING;
    exception_number = 16U;
    CHECK(I2c2BusMutex_Create(&mutex) == I2C2_MUTEX_NOT_AVAILABLE);
    CHECK(I2c2BusMutex_Acquire(&mutex, 0U) == I2C2_MUTEX_NOT_AVAILABLE);
    CHECK(I2c2BusMutex_Release(&mutex) == I2C2_MUTEX_NOT_AVAILABLE);
    CHECK(I2c2BusMutex_GetStats(&mutex, &stats) == I2C2_MUTEX_NOT_AVAILABLE);
    CHECK(I2c2BusMutex_IsOwnedByCurrentTask(&mutex, &owned) == I2C2_MUTEX_NOT_AVAILABLE);
    exception_number = 0U;
    CHECK(take_calls == 1U && give_calls == 1U);
#endif
}

int main(void)
{
    successful_lifecycle();
    allocation_timeout_and_release();
    ownership_and_recursive();
    wait_then_acquire();
    release_preemption();
    invalid_arguments_and_wrap();
    scheduler_and_isr_context();
    printf("I2C2 bus mutex: %u checks passed\n", checks);
    return EXIT_SUCCESS;
}

#else
typedef int desksense_i2c2_bus_mutex_test_disabled_t;
#endif
