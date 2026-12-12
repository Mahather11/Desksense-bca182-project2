#ifndef DESKSENSE_SOFT_I2C_H
#define DESKSENSE_SOFT_I2C_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    SOFT_I2C_OK = 0,
    SOFT_I2C_INVALID_ARGUMENT,
    SOFT_I2C_INVALID_STATE,
    SOFT_I2C_BUS_BUSY,
    SOFT_I2C_ADDRESS_NACK,
    SOFT_I2C_DATA_NACK,
    SOFT_I2C_TIMEOUT,
    SOFT_I2C_CLOCK_STRETCH_TIMEOUT,
    SOFT_I2C_BUS_STUCK,
    SOFT_I2C_TIMER_UNAVAILABLE
} SoftI2c_Result;

typedef struct {
    void *context;
    void (*scl_low)(void *context);
    void (*scl_release)(void *context);
    bool (*scl_read)(void *context);
    void (*sda_low)(void *context);
    void (*sda_release)(void *context);
    bool (*sda_read)(void *context);
    uint32_t (*cycles_now)(void *context);
    bool (*delay_cycles)(void *context, uint32_t cycles);
} SoftI2c_Port;

typedef struct {
    uint32_t cycles_per_us;
    uint16_t half_period_us;
    uint16_t clock_stretch_timeout_us;
    uint16_t transaction_timeout_us;
    uint8_t recovery_pulse_limit;
} SoftI2c_Config;

typedef struct {
    SoftI2c_Port port;
    SoftI2c_Config config;
    uint32_t transaction_start_cycles;
    bool transaction_active;
} SoftI2c_Bus;

/* Synchronous, non-ISR API. A successful Start must be paired with Stop. If a byte or repeated-start operation fails while active, the caller must attempt Stop before reusing the bus. External serialization is required for multiple callers. */
SoftI2c_Config SoftI2c_DefaultConfig(uint32_t cycles_per_us);
SoftI2c_Result SoftI2c_Init(SoftI2c_Bus *bus, const SoftI2c_Port *port,
                            const SoftI2c_Config *config);
SoftI2c_Result SoftI2c_CheckIdle(SoftI2c_Bus *bus);
SoftI2c_Result SoftI2c_RecoverBus(SoftI2c_Bus *bus);
SoftI2c_Result SoftI2c_Start(SoftI2c_Bus *bus);
SoftI2c_Result SoftI2c_RepeatedStart(SoftI2c_Bus *bus);
SoftI2c_Result SoftI2c_Stop(SoftI2c_Bus *bus);
SoftI2c_Result SoftI2c_WriteByte(SoftI2c_Bus *bus, uint8_t value);
SoftI2c_Result SoftI2c_ReadByte(SoftI2c_Bus *bus, bool acknowledge,
                                uint8_t *value);
SoftI2c_Result SoftI2c_ProbeAddress(SoftI2c_Bus *bus, uint8_t address7);
const char *SoftI2c_ResultName(SoftI2c_Result result);

#endif
