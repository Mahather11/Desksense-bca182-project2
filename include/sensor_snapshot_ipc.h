#ifndef DESKSENSE_SENSOR_SNAPSHOT_IPC_H
#define DESKSENSE_SENSOR_SNAPSHOT_IPC_H

#include "sensor_snapshot.h"

typedef enum {
    SNAPSHOT_IPC_OK = 0,
    SNAPSHOT_IPC_BAD_ARGUMENT,
    SNAPSHOT_IPC_BAD_CONTEXT,
    SNAPSHOT_IPC_ALREADY_INITIALIZED,
    SNAPSHOT_IPC_NOT_INITIALIZED,
    SNAPSHOT_IPC_ALLOCATION_FAILED,
    SNAPSHOT_IPC_EMPTY,
    SNAPSHOT_IPC_QUEUE_ERROR
} SnapshotIpcResult;

/* Single startup caller before the scheduler. After a successful call the
 * queues live for the rest of the boot. Partial allocations are rolled back. */
SnapshotIpcResult SensorSnapshotIpc_Init(void);

/* Task context with the scheduler running. Each call copies exactly one
 * typed value. Peek is non-blocking and leaves output untouched when empty. */
SnapshotIpcResult SensorSnapshotIpc_PublishEnvironmental(const EnvironmentalSnapshot *value);
SnapshotIpcResult SensorSnapshotIpc_PublishOptical(const OpticalSnapshot *value);
SnapshotIpcResult SensorSnapshotIpc_PublishMotion(const MotionSnapshot *value);
SnapshotIpcResult SensorSnapshotIpc_PeekEnvironmental(EnvironmentalSnapshot *value);
SnapshotIpcResult SensorSnapshotIpc_PeekOptical(OpticalSnapshot *value);
SnapshotIpcResult SensorSnapshotIpc_PeekMotion(MotionSnapshot *value);

#endif
