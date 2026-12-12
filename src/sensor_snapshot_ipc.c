#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)

#include "sensor_snapshot_ipc.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#if defined(__ARM_ARCH)
#include "stm32f4xx_hal.h"
#endif

enum { ENVIRONMENT_QUEUE, OPTICAL_QUEUE, MOTION_QUEUE, QUEUE_COUNT };

/* Only Init writes these handles, before any producer or consumer runs. */
static QueueHandle_t s_queues[QUEUE_COUNT];

static bool in_thread_mode(void)
{
#if defined(__ARM_ARCH)
    return __get_IPSR() == 0U;
#else
    return true;
#endif
}

SnapshotIpcResult SensorSnapshotIpc_Init(void)
{
    static const UBaseType_t sizes[QUEUE_COUNT] = {
        sizeof(EnvironmentalSnapshot), sizeof(OpticalSnapshot), sizeof(MotionSnapshot)
    };

    if (!in_thread_mode() || xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        return SNAPSHOT_IPC_BAD_CONTEXT;
    }
    if (s_queues[ENVIRONMENT_QUEUE] != NULL) {
        return SNAPSHOT_IPC_ALREADY_INITIALIZED;
    }
    for (unsigned i = 0U; i < QUEUE_COUNT; ++i) {
        s_queues[i] = xQueueCreate(1U, sizes[i]);
        if (s_queues[i] == NULL) {
            while (i > 0U) {
                --i;
                vQueueDelete(s_queues[i]);
                s_queues[i] = NULL;
            }
            return SNAPSHOT_IPC_ALLOCATION_FAILED;
        }
    }
    return SNAPSHOT_IPC_OK;
}

static SnapshotIpcResult check_access(const void *value, QueueHandle_t queue)
{
    if (value == NULL) {
        return SNAPSHOT_IPC_BAD_ARGUMENT;
    }
    if (!in_thread_mode() || xTaskGetSchedulerState() != taskSCHEDULER_RUNNING) {
        return SNAPSHOT_IPC_BAD_CONTEXT;
    }
    return queue != NULL ? SNAPSHOT_IPC_OK : SNAPSHOT_IPC_NOT_INITIALIZED;
}

static SnapshotIpcResult publish(QueueHandle_t queue, const void *value)
{
    const SnapshotIpcResult result = check_access(value, queue);
    if (result != SNAPSHOT_IPC_OK) {
        return result;
    }
    return xQueueOverwrite(queue, value) == pdPASS ? SNAPSHOT_IPC_OK : SNAPSHOT_IPC_QUEUE_ERROR;
}

static SnapshotIpcResult peek(QueueHandle_t queue, void *value)
{
    const SnapshotIpcResult result = check_access(value, queue);
    if (result != SNAPSHOT_IPC_OK) {
        return result;
    }
    return xQueuePeek(queue, value, 0U) == pdPASS ? SNAPSHOT_IPC_OK : SNAPSHOT_IPC_EMPTY;
}

SnapshotIpcResult SensorSnapshotIpc_PublishEnvironmental(const EnvironmentalSnapshot *value)
{
    return publish(s_queues[ENVIRONMENT_QUEUE], value);
}

SnapshotIpcResult SensorSnapshotIpc_PublishOptical(const OpticalSnapshot *value)
{
    return publish(s_queues[OPTICAL_QUEUE], value);
}

SnapshotIpcResult SensorSnapshotIpc_PublishMotion(const MotionSnapshot *value)
{
    return publish(s_queues[MOTION_QUEUE], value);
}

SnapshotIpcResult SensorSnapshotIpc_PeekEnvironmental(EnvironmentalSnapshot *value)
{
    return peek(s_queues[ENVIRONMENT_QUEUE], value);
}

SnapshotIpcResult SensorSnapshotIpc_PeekOptical(OpticalSnapshot *value)
{
    return peek(s_queues[OPTICAL_QUEUE], value);
}

SnapshotIpcResult SensorSnapshotIpc_PeekMotion(MotionSnapshot *value)
{
    return peek(s_queues[MOTION_QUEUE], value);
}

#else
typedef int desksense_sensor_snapshot_ipc_disabled_t;
#endif
