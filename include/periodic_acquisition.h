#ifndef DESKSENSE_PERIODIC_ACQUISITION_H
#define DESKSENSE_PERIODIC_ACQUISITION_H

#include "sensor_snapshot.h"

/* All arguments use 32-bit ticks from the same clock. Elapsed intervals
 * must be shorter than one full tick cycle, and period must be nonzero. */
static inline void PeriodicAcquisition_Record(SensorSnapshotMeta *meta,
                                              uint32_t planned, uint32_t started,
                                              uint32_t completed, uint32_t period)
{
    meta->planned_tick = planned;
    meta->start_tick = started;
    meta->completion_tick = completed;
    meta->release_jitter_ticks = started - planned;
    meta->execution_ticks = completed - started;
    meta->response_ticks = completed - planned;
    if (meta->response_ticks > period) {
        ++meta->deadline_misses;
    }
}

/* Advance past any releases already due. The caller passes the returned
 * anchor to vTaskDelayUntil so the next release is on the original grid. */
static inline uint32_t PeriodicAcquisition_SkipDue(SensorSnapshotMeta *meta,
                                                   uint32_t anchor, uint32_t now,
                                                   uint32_t period)
{
    const uint32_t skipped = (now - anchor) / period;
    meta->skipped_periods += skipped;
    return anchor + skipped * period;
}

#endif
