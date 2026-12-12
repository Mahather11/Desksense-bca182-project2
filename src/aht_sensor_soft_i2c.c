#include "aht_sensor_soft_i2c.h"

#include <stddef.h>

static SoftI2c_Result AhtSensorSoftI2c_Start(void *context)
{
    AhtSensorSoftI2c *adapter = (AhtSensorSoftI2c *)context;
    return SoftI2c_Start(adapter->bus);
}

static SoftI2c_Result AhtSensorSoftI2c_WriteByte(void *context, uint8_t value)
{
    AhtSensorSoftI2c *adapter = (AhtSensorSoftI2c *)context;
    return SoftI2c_WriteByte(adapter->bus, value);
}

static SoftI2c_Result AhtSensorSoftI2c_ReadByte(void *context,
                                                bool acknowledge,
                                                uint8_t *value)
{
    AhtSensorSoftI2c *adapter = (AhtSensorSoftI2c *)context;
    return SoftI2c_ReadByte(adapter->bus, acknowledge, value);
}

static SoftI2c_Result AhtSensorSoftI2c_Stop(void *context)
{
    AhtSensorSoftI2c *adapter = (AhtSensorSoftI2c *)context;
    return SoftI2c_Stop(adapter->bus);
}

static void AhtSensorSoftI2c_Delay(void *context, uint32_t milliseconds)
{
    AhtSensorSoftI2c *adapter = (AhtSensorSoftI2c *)context;
    adapter->delay_ms(adapter->delay_context, milliseconds);
}

bool AhtSensorSoftI2c_Bind(AhtSensorSoftI2c *adapter, SoftI2c_Bus *bus,
                           void (*delay_ms)(void *context,
                                            uint32_t milliseconds),
                           void *delay_context, AhtSensor_Port *port)
{
    if ((adapter == NULL) || (bus == NULL) || (delay_ms == NULL) ||
        (port == NULL)) {
        return false;
    }

    adapter->bus = bus;
    adapter->delay_context = delay_context;
    adapter->delay_ms = delay_ms;
    port->context = adapter;
    port->start = AhtSensorSoftI2c_Start;
    port->write_byte = AhtSensorSoftI2c_WriteByte;
    port->read_byte = AhtSensorSoftI2c_ReadByte;
    port->stop = AhtSensorSoftI2c_Stop;
    port->delay_ms = AhtSensorSoftI2c_Delay;
    return true;
}
