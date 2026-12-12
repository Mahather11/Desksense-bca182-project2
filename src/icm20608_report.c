#if defined(DESKSENSE_STEP2_ICM20608_READABLE_BUILD)

#include "icm20608_report.h"
#include <math.h>

bool Icm20608Report_Due(const Icm20608Report *window, uint32_t tick)
{
    return tick - window->start_ms >= ICM20608_REPORT_MS;
}

void Icm20608Report_StartNext(Icm20608Report *window, uint32_t tick)
{
    const uint32_t periods = (tick - window->start_ms) / ICM20608_REPORT_MS;
    *window = (Icm20608Report){.start_ms = window->start_ms + periods * ICM20608_REPORT_MS};
}

void Icm20608Report_Add(Icm20608Report *window, const Icm20608Sample *sample,
                        Icm20608Result result, HwI2c2Result bus, uint32_t comm_errors,
                        bool motion, bool event)
{
    window->comm_errors += comm_errors;
    window->latest_valid = result == ICM20608_OK;
    window->latest_motion = window->latest_valid && motion;
    if (!window->latest_valid) {
        ++window->invalid_samples;
        window->last_error = result;
        window->last_error_bus = bus;
        return;
    }

    ++window->valid_samples;
    window->latest = *sample;
    window->motion_seen |= motion;
    window->event_seen |= event;

    const float delta = fabsf(sample->accel_mag_g - 1.0f);
    if (sample->accel_mag_g > window->peak_accel_g) {
        window->peak_accel_g = sample->accel_mag_g;
    }
    if (delta > window->peak_accel_delta_g) {
        window->peak_accel_delta_g = delta;
    }
    if (sample->gyro_mag_dps > window->peak_gyro_dps) {
        window->peak_gyro_dps = sample->gyro_mag_dps;
    }
}

#else
typedef int desksense_icm20608_report_disabled_t;
#endif
