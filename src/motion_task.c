#if defined(DESKSENSE_MOTION_TASK_BUILD)

#include "motion_task.h"

#include <math.h>

#include "periodic_acquisition.h"
#include "sensor_snapshot_ipc.h"

#include "FreeRTOS.h"
#include "task.h"

#define INIT_RETRY_MS 1000U
#define REGISTER_SETTLE_TICKS (pdMS_TO_TICKS(1U) + 1U)
/* CubeF4 uses a 25 ms BUSY timeout and tests elapsed > timeout.
 * Register-address and data waits share the call's tickstart. */
#define REGISTER_CALL_TICKS pdMS_TO_TICKS(26U)
#define REGISTER_ADMISSION_TICKS (REGISTER_CALL_TICKS + REGISTER_SETTLE_TICKS)

typedef struct {
    I2c2BusMutex *mutex;
    MotionSnapshot *snapshot;
    uint32_t period;
    uint32_t planned;
    uint32_t owned_since;
    bool acquiring;
    Icm20608Result abort;
} MotionBus;

static uint32_t remaining(const MotionBus *bus)
{
    if (!bus->acquiring) {
        return UINT32_MAX;
    }
    const uint32_t elapsed = (uint32_t)xTaskGetTickCount() - bus->planned;
    return elapsed < bus->period ? bus->period - elapsed : 0U;
}

static bool reserve_transfers(void *context, unsigned count)
{
    const MotionBus *bus = context;
    return remaining(bus) >= count * REGISTER_ADMISSION_TICKS;
}

static bool delay_ms(void *context, uint32_t milliseconds)
{
    const MotionBus *bus = context;
    const TickType_t delay = pdMS_TO_TICKS(milliseconds) + 1U;
    if (remaining(bus) < delay + REGISTER_ADMISSION_TICKS) {
        return false;
    }
    vTaskDelay(delay);
    return true;
}

static Icm20608Result begin_access(void *context)
{
    MotionBus *bus = context;
    MotionSnapshot *snapshot = bus->snapshot;
    const uint32_t available = remaining(bus);
    if (available < REGISTER_ADMISSION_TICKS) {
        return ICM20608_BUDGET_EXHAUSTED;
    }
    const uint32_t max_wait = pdMS_TO_TICKS(I2C2_MUTEX_ACQUIRE_TIMEOUT_MS);
    const uint32_t room = available - REGISTER_ADMISSION_TICKS;
    const uint32_t start = xTaskGetTickCount();
    const I2c2BusMutexResult result =
        I2c2BusMutex_Acquire(bus->mutex, room < max_wait ? room : max_wait);
    const uint32_t now = xTaskGetTickCount();
    snapshot->mutex_wait_ticks += now - start;
    if (result != I2C2_MUTEX_OK) {
        snapshot->mutex_error = result;
        if (result == I2C2_MUTEX_TIMEOUT) {
            ++snapshot->meta.mutex_timeouts;
        }
        return ICM20608_MUTEX_UNAVAILABLE;
    }
    bus->owned_since = now;
    return ICM20608_OK;
}

static void end_access(void *context)
{
    MotionBus *bus = context;
    MotionSnapshot *snapshot = bus->snapshot;
    const uint32_t elapsed = (uint32_t)xTaskGetTickCount() - bus->owned_since;
    const I2c2BusMutexResult result = I2c2BusMutex_Release(bus->mutex);
    /* A failed release violates the shared bus invariant. Do not publish
     * or re-enter the driver with uncertain ownership. */
    configASSERT(result == I2C2_MUTEX_OK);
    (void)result;
    snapshot->mutex_owned_ticks += elapsed;
    if (elapsed > snapshot->mutex_owned_ticks_max) {
        snapshot->mutex_owned_ticks_max = elapsed;
    }
}

static bool prepare_transfer(MotionBus *bus)
{
    bool owned = false;
    const I2c2BusMutexResult result = I2c2BusMutex_IsOwnedByCurrentTask(bus->mutex, &owned);
    if (result != I2C2_MUTEX_OK || !owned) {
        bus->snapshot->mutex_error =
            result != I2C2_MUTEX_OK ? result : I2C2_MUTEX_OWNER_MISMATCH;
        bus->abort = ICM20608_MUTEX_UNAVAILABLE;
        return false;
    }
    if (!reserve_transfers(bus, 1U)) {
        bus->abort = ICM20608_BUDGET_EXHAUSTED;
        return false;
    }
    HwI2c2BusState state;
    if (HwI2c2_GetBusState(&state) != HW_I2C2_OK) {
        /* A HAL call can return before STOP clears. Give the controller
         * the isolated driver's bounded margin without splitting a group. */
        vTaskDelay(REGISTER_SETTLE_TICKS);
    }
    if (remaining(bus) < REGISTER_CALL_TICKS) {
        bus->abort = ICM20608_BUDGET_EXHAUSTED;
        return false;
    }
    return true;
}

static HwI2c2Result record_transfer(MotionBus *bus, uint32_t start, HwI2c2Result result)
{
    MotionSnapshot *snapshot = bus->snapshot;
    snapshot->i2c2_transaction_ticks += (uint32_t)xTaskGetTickCount() - start;
    if (result != HW_I2C2_OK) {
        ++snapshot->meta.communication_errors;
        snapshot->bus_error = result;
    }
    return result;
}

static HwI2c2Result read_register(void *context, uint8_t address, uint8_t reg,
                                  uint8_t *data, uint16_t length)
{
    MotionBus *bus = context;
    if (!prepare_transfer(bus)) {
        return HW_I2C2_NOT_READY_OR_ERROR;
    }
    const uint32_t start = xTaskGetTickCount();
    return record_transfer(bus, start, HwI2c2_ReadRegister(address, reg, data, length));
}

static HwI2c2Result write_register(void *context, uint8_t address, uint8_t reg,
                                   const uint8_t *data, uint16_t length)
{
    MotionBus *bus = context;
    if (!prepare_transfer(bus)) {
        return HW_I2C2_NOT_READY_OR_ERROR;
    }
    const uint32_t start = xTaskGetTickCount();
    return record_transfer(bus, start, HwI2c2_WriteRegister(address, reg, data, length));
}

static void publish(const MotionSnapshot *snapshot)
{
    const SnapshotIpcResult result = SensorSnapshotIpc_PublishMotion(snapshot);
    configASSERT(result == SNAPSHOT_IPC_OK);
    (void)result;
}

void MotionTask_Run(void *argument)
{
    const MotionTaskConfig *config = argument;
    MotionSnapshot snapshot = {0};
    Icm20608 sensor = {0};
    Icm20608Motion motion = {0};
    const TickType_t period = pdMS_TO_TICKS(MOTION_TASK_PERIOD_MS);
    MotionBus bus = {.mutex = config->mutex, .snapshot = &snapshot, .period = period};
    const Icm20608Port port = {
        .read = read_register, .write = write_register, .delay_ms = delay_ms,
        .context = &bus, .begin = begin_access, .end = end_access,
        .reserve = reserve_transfers
    };

    vTaskDelay(pdMS_TO_TICKS(ICM20608_POWER_SETTLE_MS) + 1U);
    TickType_t planned = xTaskGetTickCount();
    for (;;) {
        const TickType_t started = xTaskGetTickCount();
        snapshot.bus_error = HW_I2C2_OK;
        snapshot.mutex_error = I2C2_MUTEX_OK;
        snapshot.mutex_wait_ticks = 0U;
        snapshot.mutex_owned_ticks = 0U;
        snapshot.mutex_owned_ticks_max = 0U;
        snapshot.i2c2_transaction_ticks = 0U;
        bus.abort = ICM20608_OK;
        bus.acquiring = sensor.ready;
        bus.planned = planned;
        snapshot.initializing = !sensor.ready;

        if (!sensor.ready) {
            Icm20608Result initialized = ICM20608_NOT_INITIALIZED;
            if (config->startup_bus_error == HW_I2C2_OK) {
                initialized = Icm20608_Init(&sensor, &port);
            } else {
                snapshot.bus_error = config->startup_bus_error;
            }
            if (initialized == ICM20608_OK) {
                /* Start the periodic grid after initialization and settling. */
                planned = xTaskGetTickCount();
                continue;
            }
            ++snapshot.meta.sequence;
            ++snapshot.initialization_failures;
            snapshot.accel_deviation_g = 0.0f;
            const TickType_t completed = xTaskGetTickCount();
            PeriodicAcquisition_Record(&snapshot.meta, started, started, completed, UINT32_MAX);
            SensorSnapshot_RecordMotion(&snapshot, bus.abort != ICM20608_OK ? bus.abort : initialized,
                                        snapshot.bus_error, NULL, false);
            publish(&snapshot);
            vTaskDelay(pdMS_TO_TICKS(INIT_RETRY_MS));
            continue;
        }

        Icm20608Sample sample;
        Icm20608Result result = Icm20608_Read(&sensor, &sample);
        if (bus.abort != ICM20608_OK) {
            result = bus.abort;
        }
        bool active = false;
        snapshot.accel_deviation_g = 0.0f;
        if (result == ICM20608_OK) {
            snapshot.accel_deviation_g = fabsf(sample.accel_mag_g - 1.0f);
            active = Icm20608_UpdateMotion(&motion, &Icm20608_DefaultMotion,
                                          sample.accel_mag_g, sample.gyro_mag_dps);
        }
        const TickType_t completed = xTaskGetTickCount();
        if (result == ICM20608_OK && (uint32_t)(completed - planned) > period) {
            result = ICM20608_BUDGET_EXHAUSTED;
        }
        if (result == ICM20608_BUDGET_EXHAUSTED) {
            ++snapshot.budget_exhaustions;
        }
        if (result != ICM20608_OK) {
            ++snapshot.meta.acquisition_failures;
            motion = (Icm20608Motion){0};
            snapshot.accel_deviation_g = 0.0f;
            active = false;
        }
        ++snapshot.meta.sequence;
        PeriodicAcquisition_Record(&snapshot.meta, planned, started, completed, period);
        SensorSnapshot_RecordMotion(&snapshot, result, snapshot.bus_error, &sample, active);

        TickType_t anchor = PeriodicAcquisition_SkipDue(&snapshot.meta, planned, completed, period);
        publish(&snapshot);
        anchor = PeriodicAcquisition_SkipDue(&snapshot.meta, anchor, xTaskGetTickCount(), period);
        vTaskDelayUntil(&anchor, period);
        planned = anchor;
    }
}

#else
typedef int desksense_motion_task_disabled_t;
#endif
