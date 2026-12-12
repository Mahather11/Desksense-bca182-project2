#ifndef DESKSENSE_SENSOR_SNAPSHOT_H
#define DESKSENSE_SENSOR_SNAPSHOT_H

#include "aht_sensor.h"
#include "ap3216c.h"
#include "icm20608.h"
#include "i2c2_bus_mutex.h"

/* Integrated FreeRTOS runs at 1 kHz. These are project freshness limits. */
#define SENSOR_ENVIRONMENT_STALE_TICKS 6000U
#define SENSOR_OPTICAL_STALE_TICKS     3000U
#define SENSOR_MOTION_STALE_TICKS       500U

typedef struct {
    uint32_t last_success_tick;
    bool has_successful_sample;
    bool valid;
} SensorSampleValidity;

typedef enum {
    SENSOR_SAMPLE_NEVER_SUCCESSFUL = 0,
    SENSOR_SAMPLE_INVALID,
    SENSOR_SAMPLE_CURRENT,
    SENSOR_SAMPLE_STALE
} SensorSampleStatus;

typedef struct {
    uint32_t sequence;
    uint32_t planned_tick;
    uint32_t start_tick;
    uint32_t completion_tick;
    uint32_t communication_errors;
    uint32_t acquisition_failures;
    uint32_t mutex_timeouts;
    uint32_t deadline_misses;
    uint32_t skipped_periods;
    uint32_t release_jitter_ticks;
    uint32_t execution_ticks;
    uint32_t response_ticks;
    SensorSampleValidity validity;
} SensorSnapshotMeta;

typedef struct {
    SensorSnapshotMeta meta;
    AhtSensor_Result driver_error;
    AhtSensor_Measurement sample;
} EnvironmentalSnapshot;

typedef struct {
    SensorSnapshotMeta meta;
    Ap3216cResult driver_error;
    Ap3216cSample sample;
    SensorSampleValidity als;
    SensorSampleValidity proximity;
    SensorSampleValidity ir;
    HwI2c2Result startup_bus_error;
    HwI2c2Result bus_error;
    I2c2BusMutexResult mutex_error;
    uint32_t mutex_wait_ticks;
    uint32_t mutex_owned_ticks;
    uint32_t mutex_owned_ticks_max;
    uint32_t i2c2_transaction_ticks;
} OpticalSnapshot;

typedef struct {
    SensorSnapshotMeta meta;
    Icm20608Result driver_error;
    HwI2c2Result bus_error;
    Icm20608Sample sample;
    uint32_t event_count;
    uint32_t latest_event_tick;
    bool has_event;
    bool motion_active;
    bool clipped;
#if defined(DESKSENSE_MOTION_TASK_BUILD)
    bool initializing;
    I2c2BusMutexResult mutex_error;
    float accel_deviation_g;
    uint32_t initialization_failures;
    uint32_t budget_exhaustions;
    uint32_t mutex_wait_ticks;
    uint32_t mutex_owned_ticks;
    uint32_t mutex_owned_ticks_max;
    uint32_t i2c2_transaction_ticks;
#endif
} MotionSnapshot;

typedef struct {
    uint32_t last_reported_event;
} MotionEventCursor;

/* All tick values are from the same FreeRTOS clock. */
SensorSampleStatus SensorSnapshot_Status(SensorSampleValidity validity,
                                         uint32_t now, uint32_t stale_ticks);

/* One producer owns its zero-initialized working snapshot across attempts.
 * Set meta.completion_tick and the caller-owned counters before recording.
 * Pass NULL for sample if the driver did not produce a sample. */
void SensorSnapshot_RecordEnvironmental(EnvironmentalSnapshot *snapshot,
                                        AhtSensor_Result result,
                                        const AhtSensor_Measurement *sample);
void SensorSnapshot_RecordOptical(OpticalSnapshot *snapshot, Ap3216cResult result,
                                  const Ap3216cSample *sample);
void SensorSnapshot_RecordMotion(MotionSnapshot *snapshot, Icm20608Result result,
                                 HwI2c2Result bus, const Icm20608Sample *sample,
                                 bool detected_motion);

/* One private cursor per consumer. Acknowledge only the copy actually reported,
 * in order, on success. The count difference is modulo 2^32 within one boot. */
uint32_t SensorSnapshot_PendingMotion(const MotionEventCursor *cursor,
                                      const MotionSnapshot *snapshot);
void SensorSnapshot_AcknowledgeMotion(MotionEventCursor *cursor,
                                       const MotionSnapshot *reported,
                                       bool report_succeeded);

#endif
