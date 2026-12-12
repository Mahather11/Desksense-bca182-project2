#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)

#include "sensor_snapshot.h"

static void record_validity(SensorSampleValidity *validity, bool valid, uint32_t tick)
{
    validity->valid = valid;
    if (valid) {
        validity->has_successful_sample = true;
        validity->last_success_tick = tick;
    }
}

SensorSampleStatus SensorSnapshot_Status(SensorSampleValidity validity,
                                         uint32_t now, uint32_t stale_ticks)
{
    if (!validity.has_successful_sample) {
        return SENSOR_SAMPLE_NEVER_SUCCESSFUL;
    }
    if ((uint32_t)(now - validity.last_success_tick) >= stale_ticks) {
        return SENSOR_SAMPLE_STALE;
    }
    return validity.valid ? SENSOR_SAMPLE_CURRENT : SENSOR_SAMPLE_INVALID;
}

void SensorSnapshot_RecordEnvironmental(EnvironmentalSnapshot *snapshot,
                                        AhtSensor_Result result,
                                        const AhtSensor_Measurement *sample)
{
    if (sample != NULL) {
        snapshot->sample = *sample;
    } else {
        snapshot->sample = (AhtSensor_Measurement){0};
        if (result == AHT_SENSOR_OK) {
            result = AHT_SENSOR_INVALID_ARGUMENT;
        }
    }
    snapshot->driver_error = result;
    record_validity(&snapshot->meta.validity, result == AHT_SENSOR_OK && snapshot->sample.valid,
                    snapshot->meta.completion_tick);
}

void SensorSnapshot_RecordOptical(OpticalSnapshot *snapshot, Ap3216cResult result,
                                  const Ap3216cSample *sample)
{
    if (sample != NULL) {
        snapshot->sample = *sample;
    } else {
        if (result == AP3216C_OK) {
            result = AP3216C_INVALID_ARGUMENT;
        }
        const Ap3216cChannel missed = {.result = result};
        snapshot->sample = (Ap3216cSample){.als = missed, .ps = missed, .ir = missed};
    }
    snapshot->driver_error = result;
    const uint32_t tick = snapshot->meta.completion_tick;
    const bool als_ok = snapshot->sample.als.result == AP3216C_OK;
    const bool proximity_ok = snapshot->sample.ps.result == AP3216C_OK;
    const bool ir_ok = snapshot->sample.ir.result == AP3216C_OK;
    record_validity(&snapshot->als, als_ok, tick);
    record_validity(&snapshot->proximity, proximity_ok, tick);
    record_validity(&snapshot->ir, ir_ok, tick);
    record_validity(&snapshot->meta.validity, als_ok || proximity_ok || ir_ok, tick);
}

void SensorSnapshot_RecordMotion(MotionSnapshot *snapshot, Icm20608Result result,
                                 HwI2c2Result bus, const Icm20608Sample *sample,
                                 bool detected_motion)
{
    if (sample != NULL) {
        snapshot->sample = *sample;
    } else {
        snapshot->sample = (Icm20608Sample){0};
        if (result == ICM20608_OK) {
            result = ICM20608_INVALID_ARGUMENT;
        }
    }
    snapshot->driver_error = result;
    snapshot->bus_error = bus;
    snapshot->clipped = result == ICM20608_CLIPPED;
    const bool valid = result == ICM20608_OK;
    record_validity(&snapshot->meta.validity, valid, snapshot->meta.completion_tick);
    const bool active = valid && detected_motion;
    if (active && !snapshot->motion_active) {
        ++snapshot->event_count;
        snapshot->latest_event_tick = snapshot->meta.completion_tick;
        snapshot->has_event = true;
    }
    snapshot->motion_active = active;
}

uint32_t SensorSnapshot_PendingMotion(const MotionEventCursor *cursor,
                                      const MotionSnapshot *snapshot)
{
    return (uint32_t)(snapshot->event_count - cursor->last_reported_event);
}

void SensorSnapshot_AcknowledgeMotion(MotionEventCursor *cursor,
                                       const MotionSnapshot *reported,
                                       bool report_succeeded)
{
    if (report_succeeded) {
        cursor->last_reported_event = reported->event_count;
    }
}

#else
typedef int desksense_sensor_snapshot_disabled_t;
#endif
