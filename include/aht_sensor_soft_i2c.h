#ifndef DESKSENSE_AHT_SENSOR_SOFT_I2C_H
#define DESKSENSE_AHT_SENSOR_SOFT_I2C_H

#include "aht_sensor.h"

#include "soft_i2c.h"

typedef struct {
    SoftI2c_Bus *bus;
    void *delay_context;
    void (*delay_ms)(void *context, uint32_t milliseconds);
} AhtSensorSoftI2c;

bool AhtSensorSoftI2c_Bind(AhtSensorSoftI2c *adapter, SoftI2c_Bus *bus,
                           void (*delay_ms)(void *context,
                                            uint32_t milliseconds),
                           void *delay_context, AhtSensor_Port *port);

#endif
