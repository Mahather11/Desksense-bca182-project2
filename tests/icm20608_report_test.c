#include "icm20608_report.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned checks;

#define CHECK(expr) do { \
    ++checks; \
    if (!(expr)) { \
        fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

#define NEAR(actual, expected) CHECK(fabsf((actual) - (expected)) < 0.0001f)

static void add_valid(Icm20608Report *report, Icm20608Motion *motion, float a, float g,
                      uint32_t comm_errors)
{
    const Icm20608Sample sample = {
        .accel_g = {0.0f, 0.0f, a}, .gyro_dps = {g, 0.0f, 0.0f},
        .accel_mag_g = a, .gyro_mag_dps = g
    };
    const bool was_active = motion->active;
    const bool active = Icm20608_UpdateMotion(motion, &Icm20608_DefaultMotion, a, g);
    Icm20608Report_Add(report, &sample, ICM20608_OK, HW_I2C2_OK, comm_errors,
                       active, active && !was_active);
}

static void brief_motion_and_retry(void)
{
    Icm20608Report report = {.start_ms = 125U};
    Icm20608Motion motion = {0};
    for (uint32_t i = 0; i < 10U; ++i) {
        CHECK(!Icm20608Report_Due(&report, 125U + i * ICM20608_POLL_MS));
        if (i == 2U || i == 3U) {
            add_valid(&report, &motion, 0.6f, 21.0f, i == 2U ? 1U : 0U);
        } else {
            add_valid(&report, &motion, 1.05f, 2.0f, 0U);
        }
    }
    CHECK(!Icm20608Report_Due(&report, 1124U));
    CHECK(Icm20608Report_Due(&report, 1125U));
    CHECK(report.valid_samples == 10U && report.invalid_samples == 0U);
    CHECK(report.latest_valid && !report.latest_motion);
    CHECK(report.motion_seen && report.event_seen);
    CHECK(report.comm_errors == 1U && report.last_error == ICM20608_OK);
    NEAR(report.latest.accel_g[2], 1.05f);
    NEAR(report.latest.gyro_dps[0], 2.0f);
    NEAR(report.peak_accel_g, 1.05f);
    NEAR(report.peak_accel_delta_g, 0.4f);
    NEAR(report.peak_gyro_dps, 21.0f);

    Icm20608Report_StartNext(&report, 1132U);
    CHECK(report.start_ms == 1125U);
    CHECK(!report.motion_seen && !report.event_seen && !report.latest_valid);
    CHECK(report.valid_samples == 0U && report.invalid_samples == 0U && report.comm_errors == 0U);
    CHECK(report.last_error == ICM20608_OK && report.last_error_bus == HW_I2C2_OK);
    NEAR(report.peak_gyro_dps, 0.0f);
    CHECK(!Icm20608Report_Due(&report, 2124U) && Icm20608Report_Due(&report, 2125U));
}

static void failed_samples(void)
{
    Icm20608Report report = {0};
    Icm20608Motion motion = {0};
    const Icm20608Sample clipped = {.accel_mag_g = 100.0f, .gyro_mag_dps = 999.0f};

    Icm20608Report_Add(&report, &clipped, ICM20608_CLIPPED, HW_I2C2_OK, 0U, true, true);
    CHECK(report.valid_samples == 0U && report.invalid_samples == 1U);
    CHECK(!report.latest_valid && !report.latest_motion && !report.motion_seen && !report.event_seen);
    CHECK(report.comm_errors == 0U && report.last_error == ICM20608_CLIPPED);
    NEAR(report.peak_accel_g, 0.0f);

    add_valid(&report, &motion, 1.25f, 7.0f, 0U);
    CHECK(report.latest_valid && report.last_error == ICM20608_CLIPPED);
    Icm20608Report_Add(&report, NULL, ICM20608_TIMEOUT, HW_I2C2_TIMEOUT, 2U, false, false);
    CHECK(report.valid_samples == 1U && report.invalid_samples == 2U);
    CHECK(!report.latest_valid && report.comm_errors == 2U);
    CHECK(report.last_error == ICM20608_TIMEOUT && report.last_error_bus == HW_I2C2_TIMEOUT);
    NEAR(report.peak_accel_g, 1.25f);
    NEAR(report.peak_accel_delta_g, 0.25f);
    NEAR(report.peak_gyro_dps, 7.0f);

    add_valid(&report, &motion, 0.0f, 0.0f, 1U);
    CHECK(report.latest_valid && report.comm_errors == 3U);
    NEAR(report.latest.accel_mag_g, 0.0f);
    NEAR(report.peak_accel_delta_g, 1.0f);
    CHECK(report.last_error == ICM20608_TIMEOUT && report.last_error_bus == HW_I2C2_TIMEOUT);
}

static void motion_across_windows(void)
{
    Icm20608Report report = {0};
    Icm20608Motion motion = {0};

    add_valid(&report, &motion, 1.0f, 19.0f, 0U);
    CHECK(!report.event_seen && !motion.active);
    Icm20608Report_StartNext(&report, 1000U);
    add_valid(&report, &motion, 1.0f, 19.0f, 0U);
    CHECK(report.latest_motion && report.motion_seen && report.event_seen);
    Icm20608Report_StartNext(&report, 2000U);
    add_valid(&report, &motion, 1.0f, 13.0f, 0U);
    CHECK(report.latest_motion && report.motion_seen && !report.event_seen);
}

static void tick_wrap_and_late_rollover(void)
{
    Icm20608Report report = {.start_ms = UINT32_MAX - 399U};
    CHECK(!Icm20608Report_Due(&report, 599U));
    CHECK(Icm20608Report_Due(&report, 600U));
    Icm20608Report_StartNext(&report, 605U);
    CHECK(report.start_ms == 600U);
    CHECK(!Icm20608Report_Due(&report, 1599U));
    CHECK(Icm20608Report_Due(&report, 3790U));
    Icm20608Report_StartNext(&report, 3790U);
    CHECK(report.start_ms == 3600U && !Icm20608Report_Due(&report, 3790U));
}

int main(void)
{
    brief_motion_and_retry();
    failed_samples();
    motion_across_windows();
    tick_wrap_and_late_rollover();
    printf("ICM20608 summary: %u checks passed\n", checks);
    return EXIT_SUCCESS;
}
