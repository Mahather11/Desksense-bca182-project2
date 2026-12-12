#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)

#include "optical_task.h"

#include "ap3216c.h"
#include "periodic_acquisition.h"
#include "sensor_snapshot_ipc.h"

#include "FreeRTOS.h"
#include "task.h"

#define REGISTER_SETTLE_MS 1U

typedef struct {
    I2c2BusMutex *mutex;
    OpticalSnapshot *snapshot;
    uint32_t owned_since;
    bool transferred;
} OpticalBus;

static void delay_ms(uint32_t milliseconds)
{
    /* Preserve the minimum interval even just before a tick interrupt. */
    vTaskDelay(pdMS_TO_TICKS(milliseconds) + 1U);
}

static HwI2c2Result begin_access(void *context)
{
    OpticalBus *bus = context;
    OpticalSnapshot *snapshot = bus->snapshot;
    /* Give the prior STOP time to clear before taking a new group. */
    delay_ms(REGISTER_SETTLE_MS);
    const uint32_t start = xTaskGetTickCount();
    const I2c2BusMutexResult result =
        I2c2BusMutex_Acquire(bus->mutex, pdMS_TO_TICKS(I2C2_MUTEX_ACQUIRE_TIMEOUT_MS));
    const uint32_t now = xTaskGetTickCount();
    snapshot->mutex_wait_ticks += now - start;
    if (result != I2C2_MUTEX_OK) {
        if (snapshot->mutex_error == I2C2_MUTEX_OK) {
            snapshot->mutex_error = result;
        }
        if (result == I2C2_MUTEX_TIMEOUT) {
            ++snapshot->meta.mutex_timeouts;
        }
        /* The lock wait already ran. Do not trigger an AP3216C HAL retry. */
        return HW_I2C2_NOT_READY_OR_ERROR;
    }
    bus->owned_since = now;
    bus->transferred = false;
    return HW_I2C2_OK;
}

static void end_access(void *context)
{
    OpticalBus *bus = context;
    OpticalSnapshot *snapshot = bus->snapshot;
    const uint32_t elapsed = (uint32_t)xTaskGetTickCount() - bus->owned_since;
    const I2c2BusMutexResult released = I2c2BusMutex_Release(bus->mutex);
    /* Failure here violates the shared bus ownership invariant. */
    configASSERT(released == I2C2_MUTEX_OK);
    (void)released;
    snapshot->mutex_owned_ticks += elapsed;
    if (elapsed > snapshot->mutex_owned_ticks_max) {
        snapshot->mutex_owned_ticks_max = elapsed;
    }
}

static bool prepare_transfer(OpticalBus *bus)
{
    if (bus->transferred) {
        /* The second byte/readback shares the lock with the first operation. */
        delay_ms(REGISTER_SETTLE_MS);
    }
    bool owned = false;
    const I2c2BusMutexResult result = I2c2BusMutex_IsOwnedByCurrentTask(bus->mutex, &owned);
    if (result != I2C2_MUTEX_OK || !owned) {
        bus->snapshot->mutex_error = result != I2C2_MUTEX_OK ? result : I2C2_MUTEX_OWNER_MISMATCH;
        return false;
    }
    bus->transferred = true;
    return true;
}

static HwI2c2Result record_transfer(OpticalBus *bus, uint32_t start, HwI2c2Result result)
{
    OpticalSnapshot *snapshot = bus->snapshot;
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
    OpticalBus *bus = context;
    if (!prepare_transfer(bus)) {
        return HW_I2C2_NOT_READY_OR_ERROR;
    }
    const uint32_t start = xTaskGetTickCount();
    return record_transfer(bus, start, HwI2c2_ReadRegister(address, reg, data, length));
}

static HwI2c2Result write_register(void *context, uint8_t address, uint8_t reg,
                                   const uint8_t *data, uint16_t length)
{
    OpticalBus *bus = context;
    if (!prepare_transfer(bus)) {
        return HW_I2C2_NOT_READY_OR_ERROR;
    }
    const uint32_t start = xTaskGetTickCount();
    return record_transfer(bus, start, HwI2c2_WriteRegister(address, reg, data, length));
}

void OpticalTask_Run(void *argument)
{
    const OpticalTaskConfig *config = argument;
    OpticalSnapshot snapshot = {.startup_bus_error = config->startup_bus_error};
    OpticalBus bus = {.mutex = config->mutex, .snapshot = &snapshot};
    const Ap3216cPort port = {
        .read = read_register, .write = write_register, .delay_ms = delay_ms,
        .context = &bus, .begin = begin_access, .end = end_access
    };
    Ap3216c sensor = {0};
    const TickType_t period = pdMS_TO_TICKS(OPTICAL_TASK_PERIOD_MS);
    TickType_t planned = xTaskGetTickCount();

    for (;;) {
        Ap3216cSample sample;
        const Ap3216cSample *measurement = NULL;
        Ap3216cResult result = AP3216C_NOT_INITIALIZED;
        const TickType_t started = xTaskGetTickCount();
        snapshot.bus_error = HW_I2C2_OK;
        snapshot.mutex_error = I2C2_MUTEX_OK;
        snapshot.mutex_wait_ticks = 0U;
        snapshot.mutex_owned_ticks = 0U;
        snapshot.mutex_owned_ticks_max = 0U;
        snapshot.i2c2_transaction_ticks = 0U;

        if (config->startup_bus_error == HW_I2C2_OK) {
            result = sensor.ready ? AP3216C_OK : Ap3216c_Init(&sensor, &port);
            if (result == AP3216C_OK) {
                result = Ap3216c_Read(&sensor, &sample);
                measurement = &sample;
            }
        }
        const TickType_t completed = xTaskGetTickCount();

        ++snapshot.meta.sequence;
        PeriodicAcquisition_Record(&snapshot.meta, planned, started, completed, period);
        SensorSnapshot_RecordOptical(&snapshot, result, measurement);
        if (result != AP3216C_OK) {
            ++snapshot.meta.acquisition_failures;
        }
        TickType_t anchor = PeriodicAcquisition_SkipDue(&snapshot.meta, planned, completed, period);
        const SnapshotIpcResult published = SensorSnapshotIpc_PublishOptical(&snapshot);
        configASSERT(published == SNAPSHOT_IPC_OK);
        (void)published;

        anchor = PeriodicAcquisition_SkipDue(&snapshot.meta, anchor, xTaskGetTickCount(), period);
        vTaskDelayUntil(&anchor, period);
        planned = anchor;
    }
}

#else
typedef int desksense_optical_task_disabled_t;
#endif
