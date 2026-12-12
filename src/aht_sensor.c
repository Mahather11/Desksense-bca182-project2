#include "aht_sensor.h"

#include <stddef.h>
#include <string.h>

#define AHT_STATUS_BUSY_MASK 0x80U
#define AHT_STATUS_READY_MASK 0x18U
#define AHT_RAW_MASK 0x000FFFFFU
#define AHT_COMMON_MIN_TEMP_C (-40.0f)
#define AHT_COMMON_MAX_TEMP_C 85.0f
#define AHT_COMMON_MIN_RH_PERCENT 0.0f
#define AHT_COMMON_MAX_RH_PERCENT 100.0f
#define AHT_STATUS_READ_ADDRESS(address7) ((uint8_t)(((address7) << 1U) | 1U))
#define AHT_STATUS_WRITE_ADDRESS(address7) ((uint8_t)((address7) << 1U))

static AhtSensor_Result AhtSensor_MapTransport(SoftI2c_Result result)
{
    if (result == SOFT_I2C_ADDRESS_NACK) {
        return AHT_SENSOR_ADDRESS_NACK;
    }
    if (result == SOFT_I2C_DATA_NACK) {
        return AHT_SENSOR_DATA_NACK;
    }
    if (result != SOFT_I2C_OK) {
        return AHT_SENSOR_COMMUNICATION_FAILURE;
    }
    return AHT_SENSOR_OK;
}

static bool AhtSensor_PortValid(const AhtSensor_Port *port)
{
    return (port != NULL) && (port->start != NULL) &&
           (port->write_byte != NULL) && (port->read_byte != NULL) &&
           (port->stop != NULL) && (port->delay_ms != NULL);
}

static AhtSensor_Result AhtSensor_Stop(AhtSensor *sensor,
                                      AhtSensor_Result primary)
{
    AhtSensor_Result stop_result =
        AhtSensor_MapTransport(sensor->port.stop(sensor->port.context));
    if (stop_result != AHT_SENSOR_OK) {
        return AHT_SENSOR_COMMUNICATION_FAILURE;
    }
    return primary;
}

static AhtSensor_Result AhtSensor_WriteCommand(AhtSensor *sensor,
                                               const uint8_t *bytes,
                                               size_t length)
{
    AhtSensor_Result result;
    size_t index;

    result = AhtSensor_MapTransport(
        sensor->port.start(sensor->port.context));
    if (result != AHT_SENSOR_OK) {
        return result;
    }

    result = AhtSensor_MapTransport(sensor->port.write_byte(
        sensor->port.context, AHT_STATUS_WRITE_ADDRESS(sensor->address7)));
    if (result == AHT_SENSOR_DATA_NACK) {
        result = AHT_SENSOR_ADDRESS_NACK;
    }
    for (index = 0U; (result == AHT_SENSOR_OK) && (index < length); ++index) {
        result = AhtSensor_MapTransport(sensor->port.write_byte(
            sensor->port.context, bytes[index]));
    }
    return AhtSensor_Stop(sensor, result);
}

static AhtSensor_Result AhtSensor_ReadStatus(AhtSensor *sensor,
                                             uint8_t *status)
{
    AhtSensor_Result result;

    if (status == NULL) {
        return AHT_SENSOR_INVALID_ARGUMENT;
    }
    result = AhtSensor_MapTransport(
        sensor->port.start(sensor->port.context));
    if (result != AHT_SENSOR_OK) {
        return result;
    }

    result = AhtSensor_MapTransport(sensor->port.write_byte(
        sensor->port.context, AHT_STATUS_READ_ADDRESS(sensor->address7)));
    if (result == AHT_SENSOR_DATA_NACK) {
        result = AHT_SENSOR_ADDRESS_NACK;
    }
    if (result == AHT_SENSOR_OK) {
        result = AhtSensor_MapTransport(sensor->port.read_byte(
            sensor->port.context, false, status));
    }
    result = AhtSensor_Stop(sensor, result);
    if (result == AHT_SENSOR_OK) {
        sensor->last_status = *status;
    }
    return result;
}

static AhtSensor_Result AhtSensor_ReadFrame(AhtSensor *sensor,
                                            uint8_t frame[6])
{
    AhtSensor_Result result;
    size_t index;

    result = AhtSensor_MapTransport(
        sensor->port.start(sensor->port.context));
    if (result != AHT_SENSOR_OK) {
        return result;
    }

    result = AhtSensor_MapTransport(sensor->port.write_byte(
        sensor->port.context, AHT_STATUS_READ_ADDRESS(sensor->address7)));
    if (result == AHT_SENSOR_DATA_NACK) {
        result = AHT_SENSOR_ADDRESS_NACK;
    }
    if (result == AHT_SENSOR_OK) {
        result = AhtSensor_MapTransport(sensor->port.read_byte(
            sensor->port.context, true, &frame[0]));
    }
    if (result == AHT_SENSOR_OK) {
        sensor->last_status = frame[0];
        if ((frame[0] & AHT_STATUS_BUSY_MASK) != 0U) {
            result = AHT_SENSOR_BUSY_TIMEOUT;
        } else if ((frame[0] & AHT_STATUS_READY_MASK) !=
                   AHT_STATUS_READY_MASK) {
            result = AHT_SENSOR_INITIALIZATION_REQUIRED;
        } else {
            for (index = 0U; (result == AHT_SENSOR_OK) && (index < 5U);
                 ++index) {
                result = AhtSensor_MapTransport(sensor->port.read_byte(
                    sensor->port.context, index < 4U, &frame[index + 1U]));
            }
        }
    }
    return AhtSensor_Stop(sensor, result);
}

AhtSensor_Result AhtSensor_Bind(AhtSensor *sensor,
                                const AhtSensor_Port *port,
                                uint8_t address7)
{
    if ((sensor == NULL) || !AhtSensor_PortValid(port) ||
        (address7 > 0x7FU)) {
        return AHT_SENSOR_INVALID_ARGUMENT;
    }

    memset(sensor, 0, sizeof(*sensor));
    sensor->port = *port;
    sensor->address7 = address7;
    return AHT_SENSOR_OK;
}

AhtSensor_Result AhtSensor_Initialize(AhtSensor *sensor)
{
    AhtSensor_Result result;
    uint8_t status = 0U;

    if ((sensor == NULL) || !AhtSensor_PortValid(&sensor->port) ||
        (sensor->address7 > 0x7FU)) {
        return AHT_SENSOR_INVALID_ARGUMENT;
    }
    sensor->initialized = false;

    if (!sensor->startup_wait_complete) {
        sensor->port.delay_ms(sensor->port.context,
                              AHT_SENSOR_POWER_UP_DELAY_MS);
        sensor->startup_wait_complete = true;
    }

    result = AhtSensor_ReadStatus(sensor, &status);
    if (result != AHT_SENSOR_OK) {
        return result;
    }
    if ((status & AHT_STATUS_BUSY_MASK) != 0U) {
        return AHT_SENSOR_INVALID_STATUS;
    }

    /* AHT21 Data Sheet V1.0 asks for (status & 0x18) == 0x18 before
     * proceeding. If not ready, the vendor references register writes but
     * does not specify their values here. Do not guess or alternate AHT10
     * initialization commands while the physical model remains unconfirmed. */
    if ((status & AHT_STATUS_READY_MASK) != AHT_STATUS_READY_MASK) {
        return AHT_SENSOR_INITIALIZATION_REQUIRED;
    }

    sensor->initialized = true;
    return AHT_SENSOR_OK;
}

AhtSensor_Result AhtSensor_Decode(const uint8_t *frame,
                                  size_t frame_length,
                                  AhtSensor_Measurement *measurement)
{
    uint32_t raw_humidity;
    uint32_t raw_temperature;
    float humidity_percent;
    float temperature_celsius;

    if ((frame == NULL) || (measurement == NULL)) {
        return AHT_SENSOR_INVALID_ARGUMENT;
    }
    memset(measurement, 0, sizeof(*measurement));
    if (frame_length != 6U) {
        return AHT_SENSOR_INVALID_RESPONSE;
    }

    if ((frame[0] & AHT_STATUS_BUSY_MASK) != 0U) {
        return AHT_SENSOR_INVALID_STATUS;
    }
    if ((frame[0] & AHT_STATUS_READY_MASK) != AHT_STATUS_READY_MASK) {
        return AHT_SENSOR_INITIALIZATION_REQUIRED;
    }

    raw_humidity = ((uint32_t)frame[1] << 12U) |
                   ((uint32_t)frame[2] << 4U) |
                   ((uint32_t)frame[3] >> 4U);
    raw_temperature = (((uint32_t)frame[3] & 0x0FU) << 16U) |
                      ((uint32_t)frame[4] << 8U) |
                      (uint32_t)frame[5];
    if (((raw_humidity & ~AHT_RAW_MASK) != 0U) ||
        ((raw_temperature & ~AHT_RAW_MASK) != 0U)) {
        return AHT_SENSOR_INVALID_RESPONSE;
    }

    humidity_percent = (float)raw_humidity * (100.0f / 1048576.0f);
    temperature_celsius =
        ((float)raw_temperature * (200.0f / 1048576.0f)) - 50.0f;
    if ((humidity_percent < AHT_COMMON_MIN_RH_PERCENT) ||
        (humidity_percent > AHT_COMMON_MAX_RH_PERCENT) ||
        (temperature_celsius < AHT_COMMON_MIN_TEMP_C) ||
        (temperature_celsius > AHT_COMMON_MAX_TEMP_C)) {
        return AHT_SENSOR_OUT_OF_COMMON_RANGE;
    }

    measurement->status = frame[0];
    measurement->raw_humidity = raw_humidity;
    measurement->raw_temperature = raw_temperature;
    measurement->humidity_percent = humidity_percent;
    measurement->temperature_celsius = temperature_celsius;
    measurement->valid = true;
    return AHT_SENSOR_OK;
}

AhtSensor_Result AhtSensor_Read(AhtSensor *sensor,
                                AhtSensor_Measurement *measurement)
{
    static const uint8_t trigger[3] = {0xACU, 0x33U, 0x00U};
    AhtSensor_Result result;
    uint8_t frame[6] = {0U};
    uint32_t poll;

    if ((sensor == NULL) || (measurement == NULL) ||
        !AhtSensor_PortValid(&sensor->port)) {
        return AHT_SENSOR_INVALID_ARGUMENT;
    }
    memset(measurement, 0, sizeof(*measurement));
    if (!sensor->initialized) {
        return AHT_SENSOR_NOT_INITIALIZED;
    }

    sensor->port.delay_ms(sensor->port.context,
                          AHT_SENSOR_MEASUREMENT_SETTLE_MS);
    result = AhtSensor_WriteCommand(sensor, trigger, sizeof(trigger));
    if (result != AHT_SENSOR_OK) {
        return result;
    }

    sensor->port.delay_ms(sensor->port.context,
                          AHT_SENSOR_CONVERSION_WAIT_MS);
    for (poll = 0U; poll < AHT_SENSOR_BUSY_POLL_LIMIT; ++poll) {
        result = AhtSensor_ReadFrame(sensor, frame);
        if (result == AHT_SENSOR_BUSY_TIMEOUT) {
            if ((poll + 1U) >= AHT_SENSOR_BUSY_POLL_LIMIT) {
                sensor->initialized = false;
                return AHT_SENSOR_BUSY_TIMEOUT;
            }
            sensor->port.delay_ms(sensor->port.context,
                                  AHT_SENSOR_BUSY_POLL_DELAY_MS);
            continue;
        }
        if (result == AHT_SENSOR_INITIALIZATION_REQUIRED) {
            sensor->initialized = false;
            return result;
        }
        if (result != AHT_SENSOR_OK) {
            return result;
        }
        break;
    }

    if (poll >= AHT_SENSOR_BUSY_POLL_LIMIT) {
        sensor->initialized = false;
        return AHT_SENSOR_BUSY_TIMEOUT;
    }

    return AhtSensor_Decode(frame, sizeof(frame), measurement);
}

const char *AhtSensor_ResultName(AhtSensor_Result result)
{
    switch (result) {
    case AHT_SENSOR_OK:
        return "NONE";
    case AHT_SENSOR_INVALID_ARGUMENT:
        return "INVALID_ARGUMENT";
    case AHT_SENSOR_NOT_INITIALIZED:
        return "NOT_INITIALIZED";
    case AHT_SENSOR_ADDRESS_NACK:
        return "ADDRESS_NACK";
    case AHT_SENSOR_DATA_NACK:
        return "DATA_NACK";
    case AHT_SENSOR_COMMUNICATION_FAILURE:
        return "COMMUNICATION_FAILURE";
    case AHT_SENSOR_INITIALIZATION_REQUIRED:
        return "INITIALIZATION_REQUIRED_UNSUPPORTED";
    case AHT_SENSOR_INVALID_STATUS:
        return "INVALID_STATUS";
    case AHT_SENSOR_BUSY_TIMEOUT:
        return "BUSY_TIMEOUT";
    case AHT_SENSOR_INVALID_RESPONSE:
        return "INVALID_RESPONSE";
    case AHT_SENSOR_OUT_OF_COMMON_RANGE:
        return "OUT_OF_COMMON_RANGE";
    default:
        return "UNKNOWN";
    }
}
