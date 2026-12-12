#ifndef DESKSENSE_ICM20608_REPORT_H
#define DESKSENSE_ICM20608_REPORT_H

#include "icm20608.h"

#define ICM20608_REPORT_MS 1000U

typedef struct {
    uint32_t start_ms;
    uint32_t valid_samples;
    uint32_t invalid_samples;
    uint32_t comm_errors;
    Icm20608Sample latest;
    Icm20608Result last_error;
    HwI2c2Result last_error_bus;
    float peak_accel_g;
    float peak_accel_delta_g;
    float peak_gyro_dps;
    bool latest_valid;
    bool latest_motion;
    bool motion_seen;
    bool event_seen;
} Icm20608Report;

/* Give each acquisition to the window containing its start tick. */
bool Icm20608Report_Due(const Icm20608Report *window, uint32_t tick);
/* Call after reporting a due window. Unobserved whole windows are skipped. */
void Icm20608Report_StartNext(Icm20608Report *window, uint32_t tick);
void Icm20608Report_Add(Icm20608Report *window, const Icm20608Sample *sample,
                        Icm20608Result result, HwI2c2Result bus, uint32_t comm_errors,
                        bool motion, bool event);

#endif
