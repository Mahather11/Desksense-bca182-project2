#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)

#include "environmental_task.h"

#include "aht_sensor_soft_i2c.h"
#include "periodic_acquisition.h"
#include "sensor_snapshot_ipc.h"
#include "soft_i2c_stm32.h"

#include "FreeRTOS.h"
#include "task.h"

typedef struct {
    SoftI2c_Bus bus;
    AhtSensorSoftI2c adapter;
    AhtSensor sensor;
    bool bound;
} EnvironmentalSensor;

static void delay_ms(void *context, uint32_t milliseconds)
{
    (void)context;
    if (milliseconds != 0U) {
        /* Account for the fractional tick before the next tick interrupt. */
        vTaskDelay(pdMS_TO_TICKS(milliseconds) + 1U);
    }
}

static AhtSensor_Result read_candidate(EnvironmentalSensor *env,
                                       AhtSensor_Measurement *measurement)
{
    if (!env->bound) {
        AhtSensor_Port port;
        if (SoftI2cStm32_Init(&env->bus) != SOFT_I2C_OK) {
            return AHT_SENSOR_COMMUNICATION_FAILURE;
        }
        if (!AhtSensorSoftI2c_Bind(&env->adapter, &env->bus, delay_ms, NULL, &port)) {
            return AHT_SENSOR_INVALID_ARGUMENT;
        }
        const AhtSensor_Result bound = AhtSensor_Bind(&env->sensor, &port,
                                                       AHT_SENSOR_ADDRESS7_DEFAULT);
        if (bound != AHT_SENSOR_OK) {
            return bound;
        }
        env->bound = true;
    }

    if (!env->sensor.initialized) {
        const AhtSensor_Result ready = AhtSensor_Initialize(&env->sensor);
        if (ready != AHT_SENSOR_OK) {
            return ready;
        }
    }

    return AhtSensor_Read(&env->sensor, measurement);
}

void EnvironmentalTask_Run(void *argument)
{
    (void)argument;
    EnvironmentalSensor sensor = {0};
    EnvironmentalSnapshot snapshot = {0};
    const TickType_t period = pdMS_TO_TICKS(ENVIRONMENTAL_TASK_PERIOD_MS);
    TickType_t planned = xTaskGetTickCount();

    for (;;) {
        AhtSensor_Measurement measurement = {0};
        const TickType_t started = xTaskGetTickCount();
        const AhtSensor_Result result = read_candidate(&sensor, &measurement);
        const TickType_t completed = xTaskGetTickCount();

        ++snapshot.meta.sequence;
        PeriodicAcquisition_Record(&snapshot.meta, planned, started, completed, period);
        if (result == AHT_SENSOR_ADDRESS_NACK || result == AHT_SENSOR_DATA_NACK ||
            result == AHT_SENSOR_COMMUNICATION_FAILURE) {
            ++snapshot.meta.communication_errors;
            /* Recheck calibrated readiness at the next scheduled attempt. */
            sensor.sensor.initialized = false;
        }

        SensorSnapshot_RecordEnvironmental(&snapshot, result, &measurement);
        if (!snapshot.meta.validity.valid) {
            ++snapshot.meta.acquisition_failures;
        }
        TickType_t anchor = PeriodicAcquisition_SkipDue(&snapshot.meta, planned,
                                                        completed, period);
        const SnapshotIpcResult published = SensorSnapshotIpc_PublishEnvironmental(&snapshot);
        configASSERT(published == SNAPSHOT_IPC_OK);
        (void)published;

        anchor = PeriodicAcquisition_SkipDue(&snapshot.meta, anchor, xTaskGetTickCount(), period);
        vTaskDelayUntil(&anchor, period);
        planned = anchor;
    }
}

#else
typedef int desksense_environmental_task_disabled_t;
#endif
