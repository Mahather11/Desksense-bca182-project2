#ifndef DESKSENSE_I2C2_ADDRESS_PROBE_H
#define DESKSENSE_I2C2_ADDRESS_PROBE_H

#include "hw_i2c2.h"

#define I2C2_PROBE_TARGETS 3U
#define I2C2_PROBE_MAX_ATTEMPTS 2U

typedef struct {
    uint8_t address7;
    const char *candidate;
    uint8_t attempts;
    HwI2c2Result result;
} I2c2ProbeEntry;

typedef struct {
    I2c2ProbeEntry entries[I2C2_PROBE_TARGETS];
    uint8_t attempted;
    uint8_t ack;
    uint8_t failed;
    uint8_t skipped;
} I2c2ProbeReport;

/* Caller owns the bus throughout this short, synchronous diagnostic. */
I2c2ProbeReport I2c2Probe_Run(void);

#endif
