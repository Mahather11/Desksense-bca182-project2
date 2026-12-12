#if defined(DESKSENSE_STEP2_I2C2_PROBE_BUILD)

#include "i2c2_address_probe.h"

I2c2ProbeReport I2c2Probe_Run(void)
{
    I2c2ProbeReport report = {
        .entries = {
            { .address7 = 0x1EU, .candidate = "AP3216C" },
            { .address7 = 0x68U, .candidate = "ICM20608-G" },
            { .address7 = 0x10U, .candidate = "ES8388" }
        }
    };

    for (unsigned i = 0U; i < I2C2_PROBE_TARGETS; ++i) {
        I2c2ProbeEntry *entry = &report.entries[i];
        for (unsigned trial = 0U; trial < I2C2_PROBE_MAX_ATTEMPTS; ++trial) {
            bool attempted;
            entry->result = HwI2c2_Probe(entry->address7, &attempted);
            if (!attempted) {
                break;
            }
            ++entry->attempts;
            if (entry->result != HW_I2C2_NOT_READY_OR_ERROR &&
                entry->result != HW_I2C2_NACK) {
                break;
            }
        }
        if (entry->attempts == 0U) {
            ++report.skipped;
        } else {
            ++report.attempted;
            if (entry->result == HW_I2C2_OK) {
                ++report.ack;
            } else {
                ++report.failed;
            }
        }
    }
    return report;
}

#else
typedef int desksense_i2c2_address_probe_disabled_t;
#endif
