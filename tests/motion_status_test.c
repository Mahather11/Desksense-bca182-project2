#include "motion_status.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { LINE_CAPACITY = 256, LINE_COUNT = 4 };
static char s_lines[LINE_COUNT][LINE_CAPACITY];
static unsigned s_checks, s_calls, s_fail_at;
static uint16_t s_max_line;

#define CHECK(condition) do { ++s_checks; assert(condition); } while (0)

/* Use the longest wrapper name to exercise the real formatter without HAL. */
const char *HwI2c2_ResultName(HwI2c2Result result)
{
    return result == HW_I2C2_OK ? "OK" : "LINE_CONTROL_FAILED";
}

static bool transmit(const uint8_t *line, uint16_t length)
{
    assert(s_calls < LINE_COUNT && length < LINE_CAPACITY);
    assert(length >= 2U && line[length - 2U] == '\r' && line[length - 1U] == '\n');
    if (length > s_max_line) {
        s_max_line = length;
    }
    memcpy(s_lines[s_calls], line, length);
    s_lines[s_calls][length] = '\0';
    ++s_calls;
    return s_calls != s_fail_at;
}

static void reset_transmit(unsigned fail_at)
{
    memset(s_lines, 0, sizeof s_lines);
    s_calls = 0U;
    s_fail_at = fail_at;
}

static MotionSnapshot sample(void)
{
    return (MotionSnapshot){
        .meta = {.sequence = 9U, .validity = {UINT32_MAX - 100U, true, true}},
        .sample = {
            .accel_g = {-0.14f, 0.05f, 1.2f},
            .gyro_dps = {-30.25f, 15.0f, 0.25f},
            .accel_mag_g = 1.25f, .gyro_mag_dps = 33.76f, .die_temp_c = 37.29f
        },
        .accel_deviation_g = 0.25f, .motion_active = true, .has_event = true,
        .event_count = 2U, .latest_event_tick = UINT32_MAX - 100U
    };
}

static void test_validity(void)
{
    MotionSnapshot s = sample();
    MotionEventCursor cursor = {UINT32_MAX};
    reset_transmit(0U);
    CHECK(MotionStatus_Report(NULL, 20U, 2500UL, &cursor, transmit));
    CHECK(s_calls == 1U && strstr(s_lines[0], "state=EMPTY valid=0"));
    CHECK(cursor.last_reported_event == UINT32_MAX);
    reset_transmit(0U);
    CHECK(MotionStatus_Report(&s, 20U, 2500UL, &cursor, transmit));
    CHECK(s_calls == 4U && strstr(s_lines[0], "state=CURRENT valid=1 age_ms=121"));
    CHECK(strstr(s_lines[0], "ax_g=-0.14 ay_g=0.05 az_g=1.20") != NULL);
    CHECK(strstr(s_lines[0], "gx_dps=-30.25 gy_dps=15.00 gz_dps=0.25") != NULL);
    CHECK(strstr(s_lines[0], "a_mag=1.25 a_dev=0.25 g_mag=33.76 die_c=37.29 active=1") != NULL);
    CHECK(strstr(s_lines[3], "total=2 pending=3 latest_tick=4294967195") != NULL);
    CHECK(cursor.last_reported_event == 2U);

    s.meta.validity.valid = false;
    s.clipped = true;
    reset_transmit(0U);
    CHECK(MotionStatus_Report(&s, 20U, 2500UL, &cursor, transmit));
    CHECK(strstr(s_lines[0], "state=INVALID valid=0") != NULL);
    CHECK(strstr(s_lines[0], "ax_g=NA ay_g=NA az_g=NA gx_dps=NA") != NULL);
    CHECK(strstr(s_lines[0], "active=NA clipped=1") != NULL);

    s.meta.validity.valid = true;
    reset_transmit(0U);
    CHECK(MotionStatus_Report(&s, 398U, 2500UL, &cursor, transmit));
    CHECK(strstr(s_lines[0], "state=CURRENT valid=1 age_ms=499") != NULL);
    reset_transmit(0U);
    CHECK(MotionStatus_Report(&s, 399U, 2500UL, &cursor, transmit));
    CHECK(strstr(s_lines[0], "state=STALE valid=0 age_ms=500") != NULL);

    s.meta.validity.has_successful_sample = false;
    s.meta.validity.valid = false;
    s.has_event = false;
    reset_transmit(0U);
    CHECK(MotionStatus_Report(&s, 399U, 2500UL, &cursor, transmit));
    CHECK(strstr(s_lines[0], "state=NEVER_VALID valid=0 age_ms=NA") != NULL);
    CHECK(strstr(s_lines[3], "latest_tick=NA") != NULL);
}

static void test_failed_transmission(void)
{
    const MotionSnapshot s = sample();
    MotionEventCursor cursor = {0U};
    for (unsigned failed = 1U; failed <= LINE_COUNT; ++failed) {
        reset_transmit(failed);
        CHECK(!MotionStatus_Report(&s, 20U, 2500UL, &cursor, transmit));
        CHECK(s_calls == failed && cursor.last_reported_event == 0U);
    }
    reset_transmit(0U);
    CHECK(MotionStatus_Report(&s, 20U, 2500UL, &cursor, transmit));
    CHECK(strstr(s_lines[3], "total=2 pending=2") != NULL && cursor.last_reported_event == 2U);

    MotionSnapshot wrapped = s;
    wrapped.event_count = 0U;
    wrapped.latest_event_tick = 0U;
    cursor.last_reported_event = UINT32_MAX;
    reset_transmit(0U);
    CHECK(MotionStatus_Report(&wrapped, 20U, 2500UL, &cursor, transmit));
    CHECK(strstr(s_lines[3], "total=0 pending=1 latest_tick=0") != NULL);
    CHECK(cursor.last_reported_event == 0U);
}

static void test_maximum_width(void)
{
    MotionSnapshot s = sample();
    MotionEventCursor cursor = {0U};
    s.meta.sequence = s.meta.planned_tick = s.meta.start_tick = s.meta.completion_tick = UINT32_MAX;
    s.meta.execution_ticks = s.meta.release_jitter_ticks = s.meta.response_ticks = UINT32_MAX;
    s.meta.communication_errors = s.meta.acquisition_failures = s.meta.deadline_misses = UINT32_MAX;
    s.meta.skipped_periods = s.meta.mutex_timeouts = UINT32_MAX;
    s.initialization_failures = s.budget_exhaustions = s.mutex_wait_ticks = UINT32_MAX;
    s.mutex_owned_ticks = s.mutex_owned_ticks_max = s.i2c2_transaction_ticks = UINT32_MAX;
    s.event_count = s.latest_event_tick = UINT32_MAX;
    s.driver_error = ICM20608_COMMUNICATION_FAILURE;
    s.bus_error = HW_I2C2_RECOVERY_LINE_CONTROL;
    s.mutex_error = I2C2_MUTEX_RELEASE_FAILED;
    for (unsigned i = 0U; i < 3U; ++i) {
        s.sample.accel_g[i] = -2.0f;
        s.sample.gyro_dps[i] = -250.14f;
    }
    reset_transmit(0U);
    CHECK(MotionStatus_Report(&s, 20U, UINT32_MAX, &cursor, transmit));
    CHECK(s_calls == LINE_COUNT && s_max_line < LINE_CAPACITY);
    CHECK(strstr(s_lines[1], "motionStack=4294967295B") != NULL);
    CHECK(strstr(s_lines[2], "io=4294967295 ticks") != NULL);
    CHECK(strstr(s_lines[3], "pending=4294967295 latest_tick=4294967295") != NULL);
}

int main(void)
{
    test_validity();
    test_failed_transmission();
    test_maximum_width();
    printf("Motion status: %u checks passed (longest line %u bytes)\n", s_checks, (unsigned)s_max_line);
    return 0;
}
