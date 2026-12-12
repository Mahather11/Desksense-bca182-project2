#include "sensor_snapshot_ipc.h"

#include "queue.h"
#include "task.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;

#define CHECK(expr) do { \
    ++checks; \
    if (!(expr)) { \
        fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

typedef struct {
    unsigned char bytes[sizeof(MotionSnapshot) + sizeof(OpticalSnapshot)];
    UBaseType_t item_size;
    bool allocated;
    bool occupied;
} FakeQueue;

static FakeQueue slots[3];
static unsigned creates, deletes, fail_on_create;
static bool fail_write;
static int scheduler_state = taskSCHEDULER_NOT_STARTED;

int xTaskGetSchedulerState(void)
{
    return scheduler_state;
}

QueueHandle_t xQueueCreate(UBaseType_t length, UBaseType_t item_size)
{
    CHECK(scheduler_state == taskSCHEDULER_NOT_STARTED);
    CHECK(length == 1U);
    CHECK(item_size <= sizeof slots[0].bytes);
    if (++creates == fail_on_create) {
        return NULL;
    }
    for (unsigned i = 0U; i < sizeof slots / sizeof slots[0]; ++i) {
        if (!slots[i].allocated) {
            slots[i] = (FakeQueue){.item_size = item_size, .allocated = true};
            return &slots[i];
        }
    }
    CHECK(false);
    return NULL;
}

void vQueueDelete(QueueHandle_t handle)
{
    FakeQueue *queue = handle;
    CHECK(scheduler_state == taskSCHEDULER_NOT_STARTED);
    CHECK(queue != NULL && queue->allocated);
    queue->allocated = false;
    ++deletes;
}

int xQueueOverwrite(QueueHandle_t handle, const void *value)
{
    FakeQueue *queue = handle;
    CHECK(scheduler_state == taskSCHEDULER_RUNNING);
    CHECK(queue != NULL && queue->allocated && value != NULL);
    if (fail_write) {
        return pdFALSE;
    }
    memcpy(queue->bytes, value, queue->item_size);
    queue->occupied = true;
    return pdPASS;
}

int xQueuePeek(QueueHandle_t handle, void *value, TickType_t ticks)
{
    FakeQueue *queue = handle;
    CHECK(scheduler_state == taskSCHEDULER_RUNNING);
    CHECK(queue != NULL && queue->allocated && value != NULL && ticks == 0U);
    if (!queue->occupied) {
        return pdFALSE;
    }
    memcpy(value, queue->bytes, queue->item_size);
    return pdPASS;
}

static void startup_and_empty(void)
{
    EnvironmentalSnapshot env = {.meta.sequence = 0x1234U};
    OpticalSnapshot optical = {.meta.sequence = 0x4321U};
    MotionSnapshot motion = {.event_count = 0x5678U};

    CHECK(SensorSnapshotIpc_PublishEnvironmental(&env) == SNAPSHOT_IPC_BAD_CONTEXT);
    CHECK(SensorSnapshotIpc_PeekMotion(&motion) == SNAPSHOT_IPC_BAD_CONTEXT);
    scheduler_state = taskSCHEDULER_RUNNING;
    CHECK(SensorSnapshotIpc_Init() == SNAPSHOT_IPC_BAD_CONTEXT);
    CHECK(SensorSnapshotIpc_PeekEnvironmental(&env) == SNAPSHOT_IPC_NOT_INITIALIZED);
    CHECK(env.meta.sequence == 0x1234U && creates == 0U);
    scheduler_state = taskSCHEDULER_NOT_STARTED;

    for (unsigned allowance = 0U; allowance < 3U; ++allowance) {
        creates = 0U;
        deletes = 0U;
        fail_on_create = allowance + 1U;
        CHECK(SensorSnapshotIpc_Init() == SNAPSHOT_IPC_ALLOCATION_FAILED);
        CHECK(creates == allowance + 1U && deletes == allowance);
        CHECK(!slots[0].allocated && !slots[1].allocated && !slots[2].allocated);
        scheduler_state = taskSCHEDULER_RUNNING;
        CHECK(SensorSnapshotIpc_PublishOptical(&optical) == SNAPSHOT_IPC_NOT_INITIALIZED);
        scheduler_state = taskSCHEDULER_NOT_STARTED;
    }

    creates = 0U;
    fail_on_create = 0U;
    CHECK(SensorSnapshotIpc_Init() == SNAPSHOT_IPC_OK);
    CHECK(slots[0].item_size == sizeof(EnvironmentalSnapshot));
    CHECK(slots[1].item_size == sizeof(OpticalSnapshot));
    CHECK(slots[2].item_size == sizeof(MotionSnapshot));
    CHECK(SensorSnapshotIpc_Init() == SNAPSHOT_IPC_ALREADY_INITIALIZED && creates == 3U);
    scheduler_state = taskSCHEDULER_SUSPENDED;
    CHECK(SensorSnapshotIpc_PeekEnvironmental(&env) == SNAPSHOT_IPC_BAD_CONTEXT);
    scheduler_state = taskSCHEDULER_RUNNING;
    CHECK(SensorSnapshotIpc_PeekEnvironmental(NULL) == SNAPSHOT_IPC_BAD_ARGUMENT);
    CHECK(SensorSnapshotIpc_PublishMotion(NULL) == SNAPSHOT_IPC_BAD_ARGUMENT);
    CHECK(SensorSnapshotIpc_PeekEnvironmental(&env) == SNAPSHOT_IPC_EMPTY);
    CHECK(SensorSnapshotIpc_PeekOptical(&optical) == SNAPSHOT_IPC_EMPTY);
    CHECK(SensorSnapshotIpc_PeekMotion(&motion) == SNAPSHOT_IPC_EMPTY);
    CHECK(env.meta.sequence == 0x1234U && optical.meta.sequence == 0x4321U &&
          motion.event_count == 0x5678U);
}

static void environmental_validity(void)
{
    EnvironmentalSnapshot env = {.meta = {
        .sequence = 1, .planned_tick = 100U, .completion_tick = 103U,
        .communication_errors = 8U, .acquisition_failures = 9U,
        .mutex_timeouts = 0U, .deadline_misses = 2U, .skipped_periods = 1U,
        .release_jitter_ticks = 1U, .execution_ticks = 2U, .response_ticks = 3U
    }};
    EnvironmentalSnapshot out = {0};
    const AhtSensor_Measurement sample = {.valid = true, .temperature_celsius = 23.5f,
                                           .humidity_percent = 61.0f, .raw_temperature = 42U};
    SensorSnapshot_RecordEnvironmental(&env, AHT_SENSOR_BUSY_TIMEOUT, NULL);
    CHECK(SensorSnapshotIpc_PublishEnvironmental(&env) == SNAPSHOT_IPC_OK);
    CHECK(SensorSnapshotIpc_PeekEnvironmental(&out) == SNAPSHOT_IPC_OK);
    CHECK(out.driver_error == AHT_SENSOR_BUSY_TIMEOUT && !out.meta.validity.valid);
    CHECK(SensorSnapshot_Status(out.meta.validity, 103U, SENSOR_ENVIRONMENT_STALE_TICKS)
          == SENSOR_SAMPLE_NEVER_SUCCESSFUL);

    env.meta.sequence++;
    SensorSnapshot_RecordEnvironmental(&env, AHT_SENSOR_OK, &sample);
    CHECK(SensorSnapshotIpc_PublishEnvironmental(&env) == SNAPSHOT_IPC_OK);
    CHECK(SensorSnapshotIpc_PeekEnvironmental(&out) == SNAPSHOT_IPC_OK);
    CHECK(out.meta.sequence == 2U && out.sample.temperature_celsius == 23.5f &&
          out.sample.humidity_percent == 61.0f && out.sample.raw_temperature == 42U);
    CHECK(out.meta.planned_tick == 100U && out.meta.completion_tick == 103U &&
          out.meta.communication_errors == 8U && out.meta.acquisition_failures == 9U &&
          out.meta.mutex_timeouts == 0U && out.meta.deadline_misses == 2U &&
          out.meta.skipped_periods == 1U && out.meta.release_jitter_ticks == 1U &&
          out.meta.execution_ticks == 2U && out.meta.response_ticks == 3U);
    CHECK(SensorSnapshotIpc_PeekEnvironmental(&out) == SNAPSHOT_IPC_OK && out.meta.sequence == 2U);
    CHECK(out.meta.validity.has_successful_sample && out.meta.validity.last_success_tick == 103U);
    CHECK(SensorSnapshot_Status(out.meta.validity, 6102U, SENSOR_ENVIRONMENT_STALE_TICKS)
          == SENSOR_SAMPLE_CURRENT);
    CHECK(SensorSnapshot_Status(out.meta.validity, 6103U, SENSOR_ENVIRONMENT_STALE_TICKS)
          == SENSOR_SAMPLE_STALE);

    env.meta.sequence++;
    env.meta.completion_tick = 200U;
    SensorSnapshot_RecordEnvironmental(&env, AHT_SENSOR_COMMUNICATION_FAILURE, NULL);
    CHECK(env.meta.validity.last_success_tick == 103U && !env.meta.validity.valid);
    CHECK(SensorSnapshot_Status(env.meta.validity, 200U, SENSOR_ENVIRONMENT_STALE_TICKS)
          == SENSOR_SAMPLE_INVALID);
    CHECK(SensorSnapshot_Status(env.meta.validity, 6104U, SENSOR_ENVIRONMENT_STALE_TICKS)
          == SENSOR_SAMPLE_STALE);

    fail_write = true;
    CHECK(SensorSnapshotIpc_PublishEnvironmental(&env) == SNAPSHOT_IPC_QUEUE_ERROR);
    fail_write = false;
    CHECK(SensorSnapshotIpc_PeekEnvironmental(&out) == SNAPSHOT_IPC_OK && out.meta.sequence == 2U);
    CHECK(SensorSnapshotIpc_PublishEnvironmental(&env) == SNAPSHOT_IPC_OK);
    CHECK(SensorSnapshotIpc_PeekEnvironmental(&out) == SNAPSHOT_IPC_OK && out.meta.sequence == 3U);
    CHECK(!out.sample.valid && out.meta.validity.last_success_tick == 103U);
}

static void optical_independence(void)
{
    OpticalSnapshot optical = {.meta.completion_tick = UINT32_MAX - 10U};
    OpticalSnapshot out = {0};
    Ap3216cSample partial = {
        .als = {.raw = 125U},
        .ps = {.result = AP3216C_COMMUNICATION_FAILURE, .bus_result = HW_I2C2_NACK},
        .ir = {.raw = 18U},
        .lux_available = true,
        .lux_x10000 = 71000U
    };

    SensorSnapshot_RecordOptical(&optical, AP3216C_COMMUNICATION_FAILURE, &partial);
    CHECK(SensorSnapshotIpc_PublishOptical(&optical) == SNAPSHOT_IPC_OK);
    CHECK(SensorSnapshotIpc_PeekOptical(&out) == SNAPSHOT_IPC_OK);
    CHECK(out.driver_error == AP3216C_COMMUNICATION_FAILURE && out.meta.validity.valid);
    CHECK(out.sample.lux_available && out.sample.lux_x10000 == 71000U &&
          out.sample.als.raw == 125U && out.sample.ir.raw == 18U);
    CHECK(out.sample.ps.bus_result == HW_I2C2_NACK && !out.proximity.has_successful_sample);
    CHECK(SensorSnapshot_Status(out.als, 2988U, SENSOR_OPTICAL_STALE_TICKS) == SENSOR_SAMPLE_CURRENT);
    CHECK(SensorSnapshot_Status(out.als, 2989U, SENSOR_OPTICAL_STALE_TICKS) == SENSOR_SAMPLE_STALE);
    CHECK(SensorSnapshot_Status(out.proximity, 2989U, SENSOR_OPTICAL_STALE_TICKS)
          == SENSOR_SAMPLE_NEVER_SUCCESSFUL);

    optical.meta.completion_tick = 20U;
    partial.als.result = AP3216C_COMMUNICATION_FAILURE;
    partial.lux_available = false;
    partial.ps = (Ap3216cChannel){.raw = 99U};
    partial.ir.result = AP3216C_IR_OVERFLOW;
    partial.ir_overflow = true;
    partial.object_detected = true;
    SensorSnapshot_RecordOptical(&optical, AP3216C_COMMUNICATION_FAILURE, &partial);
    CHECK(optical.als.last_success_tick == UINT32_MAX - 10U && !optical.als.valid);
    CHECK(optical.ir.last_success_tick == UINT32_MAX - 10U && !optical.ir.valid);
    CHECK(optical.proximity.last_success_tick == 20U && optical.proximity.valid);
    CHECK(optical.meta.validity.last_success_tick == 20U && optical.meta.validity.valid);
    CHECK(optical.sample.object_detected && optical.sample.ps.raw == 99U &&
          optical.sample.ir_overflow && !optical.sample.lux_available);

    optical.meta.completion_tick = 21U;
    SensorSnapshot_RecordOptical(&optical, AP3216C_COMMUNICATION_FAILURE, NULL);
    CHECK(!optical.meta.validity.valid && optical.meta.validity.last_success_tick == 20U);
    CHECK(SensorSnapshot_Status(optical.proximity, 21U, SENSOR_OPTICAL_STALE_TICKS) == SENSOR_SAMPLE_INVALID);
    CHECK(SensorSnapshot_Status(optical.als, 2989U, SENSOR_OPTICAL_STALE_TICKS) == SENSOR_SAMPLE_STALE);
    CHECK(optical.sample.als.result == AP3216C_COMMUNICATION_FAILURE &&
          optical.sample.ps.result == AP3216C_COMMUNICATION_FAILURE &&
          optical.sample.ir.result == AP3216C_COMMUNICATION_FAILURE);

    const Ap3216cSample saturated = {
        .als = {.raw = UINT16_MAX},
        .ps = {.result = AP3216C_IR_OVERFLOW}, .ps_overflow = true,
        .ir = {.result = AP3216C_IR_OVERFLOW}, .ir_overflow = true,
        .als_full_scale = true
    };
    SensorSnapshot_RecordOptical(&optical, AP3216C_IR_OVERFLOW, &saturated);
    CHECK(optical.als.valid && optical.sample.als_full_scale && !optical.sample.lux_available);
    CHECK(!optical.proximity.valid && optical.sample.ps_overflow);
}

static void motion_retention(void)
{
    MotionSnapshot producer = {.meta.completion_tick = UINT32_MAX - 3U, .event_count = UINT32_MAX - 1U};
    MotionSnapshot read = {0}, later = {0};
    MotionEventCursor first = {.last_reported_event = UINT32_MAX - 1U};
    MotionEventCursor second = first;
    const Icm20608Sample sample = {.raw_available = true, .accel_raw = {4, 0, 16384},
        .gyro_raw = {131, 0, 0}, .accel_g = {0.0f, 0.0f, 1.0f}, .gyro_dps = {1.0f, 0.0f, 0.0f},
        .die_temp_c = 26.0f, .accel_mag_g = 1.0f, .gyro_mag_dps = 1.0f};

    SensorSnapshot_RecordMotion(&producer, ICM20608_OK, HW_I2C2_OK, &sample, true);
    CHECK(producer.motion_active && producer.event_count == UINT32_MAX &&
          producer.has_event && producer.latest_event_tick == UINT32_MAX - 3U);
    CHECK(SensorSnapshotIpc_PublishMotion(&producer) == SNAPSHOT_IPC_OK);

    producer.meta.completion_tick++;
    SensorSnapshot_RecordMotion(&producer, ICM20608_OK, HW_I2C2_OK, &sample, true);
    CHECK(producer.event_count == UINT32_MAX && producer.latest_event_tick == UINT32_MAX - 3U);
    SensorSnapshot_RecordMotion(&producer, ICM20608_CLIPPED, HW_I2C2_OK, &sample, true);
    CHECK(producer.clipped && producer.sample.raw_available && !producer.motion_active);
    CHECK(!producer.meta.validity.valid && producer.meta.validity.last_success_tick == UINT32_MAX - 2U);
    CHECK(producer.event_count == UINT32_MAX);

    producer.meta.completion_tick = 0U;
    SensorSnapshot_RecordMotion(&producer, ICM20608_OK, HW_I2C2_OK, &sample, true);
    CHECK(producer.event_count == 0U && producer.has_event && producer.latest_event_tick == 0U);
    CHECK(producer.meta.validity.has_successful_sample && producer.meta.validity.last_success_tick == 0U);
    CHECK(SensorSnapshotIpc_PublishMotion(&producer) == SNAPSHOT_IPC_OK);
    CHECK(SensorSnapshotIpc_PeekMotion(&read) == SNAPSHOT_IPC_OK);
    CHECK(read.sample.accel_raw[2] == 16384 && read.sample.gyro_raw[0] == 131 &&
          read.sample.die_temp_c == 26.0f && read.sample.accel_mag_g == 1.0f &&
          read.sample.gyro_mag_dps == 1.0f);
    CHECK(SensorSnapshot_Status(read.meta.validity, 499U, SENSOR_MOTION_STALE_TICKS) == SENSOR_SAMPLE_CURRENT);
    CHECK(SensorSnapshot_Status(read.meta.validity, 500U, SENSOR_MOTION_STALE_TICKS) == SENSOR_SAMPLE_STALE);
    CHECK(SensorSnapshot_PendingMotion(&first, &read) == 2U);
    SensorSnapshot_AcknowledgeMotion(&first, &read, false);
    CHECK(SensorSnapshot_PendingMotion(&first, &read) == 2U);

    producer.meta.completion_tick = 100U;
    SensorSnapshot_RecordMotion(&producer, ICM20608_TIMEOUT, HW_I2C2_TIMEOUT, NULL, false);
    CHECK(!producer.motion_active && producer.event_count == 0U && !producer.sample.raw_available);
    CHECK(!producer.meta.validity.valid && producer.meta.validity.last_success_tick == 0U &&
          producer.bus_error == HW_I2C2_TIMEOUT && producer.driver_error == ICM20608_TIMEOUT);
    producer.meta.completion_tick = 200U;
    SensorSnapshot_RecordMotion(&producer, ICM20608_OK, HW_I2C2_OK, &sample, true);
    CHECK(SensorSnapshotIpc_PublishMotion(&producer) == SNAPSHOT_IPC_OK);

    SensorSnapshot_AcknowledgeMotion(&first, &read, true);
    CHECK(SensorSnapshotIpc_PeekMotion(&later) == SNAPSHOT_IPC_OK);
    CHECK(later.event_count == 1U && later.latest_event_tick == 200U);
    CHECK(SensorSnapshot_PendingMotion(&first, &later) == 1U);
    CHECK(SensorSnapshot_PendingMotion(&second, &later) == 3U);
    SensorSnapshot_AcknowledgeMotion(&first, &later, true);
    CHECK(SensorSnapshot_PendingMotion(&first, &later) == 0U);
    CHECK(SensorSnapshot_PendingMotion(&second, &later) == 3U);
}

int main(void)
{
    startup_and_empty();
    environmental_validity();
    optical_independence();
    motion_retention();
    printf("Sensor snapshot IPC: %u checks passed\n", checks);
    return EXIT_SUCCESS;
}
