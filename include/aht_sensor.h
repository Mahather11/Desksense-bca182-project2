#ifndef DESKSENSE_AHT_SENSOR_H
#define DESKSENSE_AHT_SENSOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "soft_i2c.h"

#define AHT_SENSOR_ADDRESS7_DEFAULT 0x38U
#define AHT_SENSOR_BUSY_POLL_LIMIT 5U
#define AHT_SENSOR_BUSY_POLL_DELAY_MS 10U
#define AHT_SENSOR_POWER_UP_DELAY_MS 100U
#define AHT_SENSOR_MEASUREMENT_SETTLE_MS 10U
#define AHT_SENSOR_CONVERSION_WAIT_MS 80U

/* The core drives the existing bit-banged I2C transaction primitives. */
typedef struct {
    void *context;
    SoftI2c_Result (*start)(void *context);
    SoftI2c_Result (*write_byte)(void *context, uint8_t value);
    SoftI2c_Result (*read_byte)(void *context, bool acknowledge,
                                uint8_t *value);
    SoftI2c_Result (*stop)(void *context);
    void (*delay_ms)(void *context, uint32_t milliseconds);
} AhtSensor_Port;

typedef enum {
    AHT_SENSOR_OK = 0,
    AHT_SENSOR_INVALID_ARGUMENT,
    AHT_SENSOR_NOT_INITIALIZED,
    AHT_SENSOR_ADDRESS_NACK,
    AHT_SENSOR_DATA_NACK,
    AHT_SENSOR_COMMUNICATION_FAILURE,
    AHT_SENSOR_INITIALIZATION_REQUIRED,
    AHT_SENSOR_INVALID_STATUS,
    AHT_SENSOR_BUSY_TIMEOUT,
    AHT_SENSOR_INVALID_RESPONSE,
    AHT_SENSOR_OUT_OF_COMMON_RANGE
} AhtSensor_Result;

typedef struct {
    AhtSensor_Port port;
    uint8_t address7;
    uint8_t last_status;
    bool startup_wait_complete;
    bool initialized;
} AhtSensor;

typedef struct {
    bool valid;
    uint8_t status;
    uint32_t raw_humidity;
    uint32_t raw_temperature;
    float humidity_percent;
    float temperature_celsius;
} AhtSensor_Measurement;

AhtSensor_Result AhtSensor_Bind(AhtSensor *sensor,
                                const AhtSensor_Port *port,
                                uint8_t address7);
/* Waits for power-up and accepts only the documented calibrated-ready state.
 * It intentionally performs no model-specific initialization writes. */
AhtSensor_Result AhtSensor_Initialize(AhtSensor *sensor);
AhtSensor_Result AhtSensor_Read(AhtSensor *sensor,
                                AhtSensor_Measurement *measurement);
AhtSensor_Result AhtSensor_Decode(const uint8_t *frame,
                                  size_t frame_length,
                                  AhtSensor_Measurement *measurement);
const char *AhtSensor_ResultName(AhtSensor_Result result);

#endif
