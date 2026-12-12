#if defined(DESKSENSE_MOTION_TASK_BUILD)

#include "motion_status.h"

#include <stdarg.h>
#include <stdio.h>

#include "diagnostic_status.h"

static bool send(MotionStatus_Transmit transmit, const char *format, ...)
{
    char line[DIAGNOSTIC_STATUS_RECORD_CAPACITY];
    va_list args;
    va_start(args, format);
    const int length = vsnprintf(line, sizeof line, format, args);
    va_end(args);
    return length >= 0 && (size_t)length < sizeof line &&
           transmit((const uint8_t *)line, (uint16_t)length);
}

static const char *state_name(SensorSampleStatus status)
{
    switch (status) {
    case SENSOR_SAMPLE_NEVER_SUCCESSFUL: return "NEVER_VALID";
    case SENSOR_SAMPLE_CURRENT:          return "CURRENT";
    case SENSOR_SAMPLE_STALE:            return "STALE";
    case SENSOR_SAMPLE_INVALID:          return "INVALID";
    }
    return "INVALID";
}

static void scaled_hundredths(char *out, size_t size, float input)
{
    const long rounded = (long)(input * 100.0f + (input >= 0.0f ? 0.5f : -0.5f));
    const unsigned long magnitude = (unsigned long)(rounded < 0 ? -rounded : rounded);
    (void)snprintf(out, size, "%s%lu.%02lu", rounded < 0 ? "-" : "",
                   magnitude / 100UL, magnitude % 100UL);
}

static bool send_sample(const MotionSnapshot *s, uint32_t now, MotionStatus_Transmit transmit)
{
    const SensorSampleStatus status = SensorSnapshot_Status(s->meta.validity, now,
                                                             SENSOR_MOTION_STALE_TICKS);
    char age[11] = "NA";
    char axes[6][14] = {"NA", "NA", "NA", "NA", "NA", "NA"};
    char a_mag[14] = "NA", a_dev[14] = "NA", g_mag[14] = "NA", die[14] = "NA";
    const bool valid = status == SENSOR_SAMPLE_CURRENT;
    if (s->meta.validity.has_successful_sample) {
        (void)snprintf(age, sizeof age, "%lu", (unsigned long)(now - s->meta.validity.last_success_tick));
    }
    if (valid) {
        for (unsigned i = 0U; i < 3U; ++i) {
            scaled_hundredths(axes[i], sizeof axes[i], s->sample.accel_g[i]);
            scaled_hundredths(axes[i + 3U], sizeof axes[i + 3U], s->sample.gyro_dps[i]);
        }
        scaled_hundredths(a_mag, sizeof a_mag, s->sample.accel_mag_g);
        scaled_hundredths(a_dev, sizeof a_dev, s->accel_deviation_g);
        scaled_hundredths(g_mag, sizeof g_mag, s->sample.gyro_mag_dps);
        scaled_hundredths(die, sizeof die, s->sample.die_temp_c);
    }
    return send(transmit, "motion seq=%lu state=%s valid=%u age_ms=%s "
                "ax_g=%s ay_g=%s az_g=%s gx_dps=%s gy_dps=%s gz_dps=%s "
                "a_mag=%s a_dev=%s g_mag=%s die_c=%s active=%s clipped=%u\r\n",
                (unsigned long)s->meta.sequence, state_name(status), (unsigned)valid, age,
                axes[0], axes[1], axes[2], axes[3], axes[4], axes[5], a_mag, a_dev, g_mag, die,
                valid ? (s->motion_active ? "1" : "0") : "NA", (unsigned)s->clipped);
}

bool MotionStatus_Report(const MotionSnapshot *snapshot, uint32_t now,
                          unsigned long stack_bytes, MotionEventCursor *cursor,
                          MotionStatus_Transmit transmit)
{
    if (snapshot == NULL) {
        return send(transmit, "motion seq=NA state=EMPTY valid=0 motionStack=%luB\r\n", stack_bytes);
    }
    const MotionSnapshot *s = snapshot;
    const SensorSnapshotMeta *m = &s->meta;
    char event_tick[11] = "NA";
    if (s->has_event) {
        (void)snprintf(event_tick, sizeof event_tick, "%lu", (unsigned long)s->latest_event_tick);
    }
    const bool sent = send_sample(s, now, transmit) &&
        send(transmit, "motion_diag err=%s bus=%s lock=%u init=%u init_fail=%lu "
              "comm=%lu fail=%lu miss=%lu skip=%lu to=%lu budget=%lu motionStack=%luB\r\n",
              Icm20608_ResultName(s->driver_error), HwI2c2_ResultName(s->bus_error),
              (unsigned)s->mutex_error, (unsigned)s->initializing,
              (unsigned long)s->initialization_failures, (unsigned long)m->communication_errors,
              (unsigned long)m->acquisition_failures, (unsigned long)m->deadline_misses,
              (unsigned long)m->skipped_periods, (unsigned long)m->mutex_timeouts,
              (unsigned long)s->budget_exhaustions, stack_bytes) &&
        send(transmit, "motion_time planned=%lu start=%lu end=%lu jitter=%lu exec=%lu "
              "response=%lu wait=%lu held=%lu held_max=%lu io=%lu ticks\r\n",
              (unsigned long)m->planned_tick, (unsigned long)m->start_tick,
              (unsigned long)m->completion_tick, (unsigned long)m->release_jitter_ticks,
              (unsigned long)m->execution_ticks, (unsigned long)m->response_ticks,
              (unsigned long)s->mutex_wait_ticks, (unsigned long)s->mutex_owned_ticks,
              (unsigned long)s->mutex_owned_ticks_max, (unsigned long)s->i2c2_transaction_ticks) &&
        send(transmit, "motion_events total=%lu pending=%lu latest_tick=%s\r\n",
              (unsigned long)s->event_count,
              (unsigned long)SensorSnapshot_PendingMotion(cursor, s), event_tick);
    SensorSnapshot_AcknowledgeMotion(cursor, s, sent);
    return sent;
}

#else
typedef int desksense_motion_status_disabled_t;
#endif
