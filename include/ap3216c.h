#ifndef DESKSENSE_AP3216C_H
#define DESKSENSE_AP3216C_H

#include "hw_i2c2.h"

#define AP3216C_ADDRESS7 0x1EU
#define AP3216C_POWER_SETTLE_MS 20U
#define AP3216C_FIRST_CONVERSION_MS 200U
#define AP3216C_POLL_MS 1000U

typedef enum {
    AP3216C_OK = 0,
    AP3216C_INVALID_ARGUMENT,
    AP3216C_NOT_INITIALIZED,
    AP3216C_COMMUNICATION_FAILURE,
    AP3216C_INVALID_CONFIGURATION,
    AP3216C_INVALID_RESPONSE,
    AP3216C_IR_OVERFLOW
} Ap3216cResult;

typedef struct {
#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)
    HwI2c2Result (*read)(void *context, uint8_t address7, uint8_t reg,
                         uint8_t *data, uint16_t len);
    HwI2c2Result (*write)(void *context, uint8_t address7, uint8_t reg,
                          const uint8_t *data, uint16_t len);
    void (*delay_ms)(uint32_t ms);
    void *context;
    HwI2c2Result (*begin)(void *context);
    void (*end)(void *context);
#else
    HwI2c2Result (*read)(uint8_t address7, uint8_t reg, uint8_t *data, uint16_t len);
    HwI2c2Result (*write)(uint8_t address7, uint8_t reg, const uint8_t *data,
                          uint16_t len);
    void (*delay_ms)(uint32_t ms);
#endif
} Ap3216cPort;

typedef struct {
    Ap3216cPort port;
    bool ready;
    uint8_t mode;
    uint8_t als_range;
    uint8_t als_calibration;
    uint8_t ps_config;
    uint8_t ps_mean;
    uint8_t ps_wait;
    uint8_t last_reg;
    HwI2c2Result last_bus_result;
} Ap3216c;

typedef struct {
    uint16_t raw;
    Ap3216cResult result;
    HwI2c2Result bus_result;
} Ap3216cChannel;

typedef struct {
    Ap3216cChannel als, ps, ir;
    bool als_full_scale;
    bool lux_available;
    uint32_t lux_x10000;
    bool ir_overflow;
    bool ps_overflow;
    bool object_detected;
} Ap3216cSample;

/* The startup owner waits AP3216C_POWER_SETTLE_MS after power-up.
 * The integrated port brackets each register group with begin/end.
 * The isolated diagnostic is the sole bus owner. */
Ap3216cResult Ap3216c_Init(Ap3216c *dev, const Ap3216cPort *port);
Ap3216cResult Ap3216c_Read(Ap3216c *dev, Ap3216cSample *sample);

/* Rev 0.86 published per-count scale, provisional pending physical checks.
 * Unity calibration and a raw value below full scale are required. */
bool Ap3216c_EstimateLux(uint8_t range, uint8_t calibration, uint16_t raw,
                        uint32_t *lux_x10000);
const char *Ap3216c_ResultName(Ap3216cResult result);

#endif
