#ifndef DESKSENSE_I2C2_BUS_MUTEX_H
#define DESKSENSE_I2C2_BUS_MUTEX_H

#include <stdbool.h>
#include <stdint.h>

/* The acquire API caps waits at 50 ticks (50 ms at the configured 1 kHz). */
#define I2C2_MUTEX_ACQUIRE_TIMEOUT_MS 50U

typedef enum {
    I2C2_MUTEX_OK = 0,
    I2C2_MUTEX_RESULT_OK = I2C2_MUTEX_OK,
    I2C2_MUTEX_INVALID_ARGUMENT,
    I2C2_MUTEX_NOT_CREATED,
    I2C2_MUTEX_NOT_ACQUIRED,
    I2C2_MUTEX_ALREADY_OWNED,
    I2C2_MUTEX_ALREADY_CREATED,
    I2C2_MUTEX_TIMEOUT,
    I2C2_MUTEX_OWNER_MISMATCH,
    I2C2_MUTEX_RELEASE_FAILED,
    I2C2_MUTEX_NOT_AVAILABLE
} I2c2BusMutexResult;

typedef struct {
    uint32_t acquisition_count;
    uint32_t release_count;
    uint32_t timeout_count;
    uint32_t owner_mismatch_count;
    uint32_t recursive_attempt_count;
    uint32_t wait_ticks_last;
    uint32_t wait_ticks_max;
    uint32_t ownership_ticks_last;
    uint32_t ownership_ticks_max;
} I2c2BusMutexStats;

typedef struct I2c2BusMutex {
    void *handle;
    void *owner;
    uint32_t owned_since_tick;
    bool created;
    bool acquired;
    I2c2BusMutexStats stats;
} I2c2BusMutex;

I2c2BusMutexResult I2c2BusMutex_Create(I2c2BusMutex *mutex);
/* Call from a task outside critical sections. A positive timeout requires a
 * running scheduler. A zero timeout still attempts to take the kernel mutex. */
I2c2BusMutexResult I2c2BusMutex_Acquire(I2c2BusMutex *mutex,
                                        uint32_t timeout_ticks);
I2c2BusMutexResult I2c2BusMutex_Release(I2c2BusMutex *mutex);
I2c2BusMutexResult I2c2BusMutex_GetStats(I2c2BusMutex *mutex,
                                         I2c2BusMutexStats *stats);
I2c2BusMutexResult I2c2BusMutex_IsOwnedByCurrentTask(
    I2c2BusMutex *mutex, bool *owned);

#endif
