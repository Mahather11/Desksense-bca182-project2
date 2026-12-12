#if defined(DESKSENSE_STEP2_AP3216C_BUILD) || defined(DESKSENSE_STEP2_INTEGRATED_BUILD)

#include "ap3216c.h"

#include <stddef.h>

/* Lite-On AP3216C Rev 0.86, pp. 11?18 and 20?25. */
enum {
    REG_SYSTEM = 0x00U,
    REG_IR_LOW = 0x0AU,
    REG_ALS_LOW = 0x0CU,
    REG_PS_LOW = 0x0EU,
    REG_ALS_CONFIG = 0x10U,
    REG_ALS_CAL = 0x19U,
    REG_PS_CONFIG = 0x20U,
    REG_PS_MEAN = 0x23U,
    REG_PS_WAIT = 0x24U,
    MODE_MASK = 0x07U,
    MODE_OFF = 0U,
    MODE_CONTINUOUS = 3U,
    ALS_RANGE_MASK = 0x30U,
    ALS_RANGE_SHIFT = 4U,
    ALS_CAL_UNITY = 0x40U,
    IR_OVERFLOW_FLAG = 0x80U,
    IR_LOW_DATA_MASK = 0x03U,
    PS_OVERFLOW_FLAG = 0x40U,
    PS_OBJECT_FLAG = 0x80U,
    PS_LOW_DATA_MASK = 0x0FU,
    PS_HIGH_DATA_MASK = 0x3FU,
    PS_INTEGRATION_MASK = 0xF0U,
    PS_MEAN_MASK = 0x03U,
    PS_WAIT_MASK = 0x3FU,
    READ_ATTEMPTS = 2U,
    RETRY_MS = 5U
};

#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)
#define PORT_CONTEXT(dev) (dev)->port.context,

static HwI2c2Result begin_access(Ap3216c *dev, uint8_t reg)
{
    dev->last_reg = reg;
    dev->last_bus_result = dev->port.begin(dev->port.context);
    return dev->last_bus_result;
}

static void end_access(Ap3216c *dev)
{
    dev->port.end(dev->port.context);
}
#else
#define PORT_CONTEXT(dev)
#define begin_access(dev, reg) HW_I2C2_OK
#define end_access(dev) ((void)0)
#endif

static HwI2c2Result read_byte(Ap3216c *dev, uint8_t reg, uint8_t *byte)
{
    dev->last_reg = reg;
    dev->last_bus_result = dev->port.read(PORT_CONTEXT(dev) AP3216C_ADDRESS7, reg, byte, 1U);
    return dev->last_bus_result;
}

#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)
static HwI2c2Result read_single(Ap3216c *dev, uint8_t reg, uint8_t *data)
{
    const HwI2c2Result acquired = begin_access(dev, reg);
    if (acquired != HW_I2C2_OK) {
        return acquired;
    }
    const HwI2c2Result result = read_byte(dev, reg, data);
    end_access(dev);
    return result;
}
#else
#define read_single read_byte
#endif

static Ap3216cResult set_mode(Ap3216c *dev, uint8_t mode)
{
    uint8_t readback;
    if (begin_access(dev, REG_SYSTEM) != HW_I2C2_OK) {
        return AP3216C_COMMUNICATION_FAILURE;
    }
    dev->last_reg = REG_SYSTEM;
    dev->last_bus_result = dev->port.write(PORT_CONTEXT(dev) AP3216C_ADDRESS7, REG_SYSTEM, &mode, 1U);
    const bool ok = dev->last_bus_result == HW_I2C2_OK &&
                    read_byte(dev, REG_SYSTEM, &readback) == HW_I2C2_OK;
    end_access(dev);
    if (!ok) {
        return AP3216C_COMMUNICATION_FAILURE;
    }
    dev->mode = readback & MODE_MASK;
    return dev->mode == mode ? AP3216C_OK : AP3216C_INVALID_CONFIGURATION;
}

Ap3216cResult Ap3216c_Init(Ap3216c *dev, const Ap3216cPort *port)
{
    uint8_t als_config;
    uint8_t mode;
    Ap3216cResult result;

    if (dev == NULL) {
        return AP3216C_INVALID_ARGUMENT;
    }
    dev->ready = false;
    if (port == NULL || port->read == NULL || port->write == NULL ||
        port->delay_ms == NULL
#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)
        || port->begin == NULL || port->end == NULL
#endif
    ) {
        return AP3216C_INVALID_ARGUMENT;
    }
    Ap3216cPort callbacks = *port;
    *dev = (Ap3216c){ .port = callbacks };

    if (read_single(dev, REG_SYSTEM, &mode) != HW_I2C2_OK ||
        read_single(dev, REG_ALS_CONFIG, &als_config) != HW_I2C2_OK ||
        read_single(dev, REG_ALS_CAL, &dev->als_calibration) != HW_I2C2_OK ||
        read_single(dev, REG_PS_CONFIG, &dev->ps_config) != HW_I2C2_OK ||
        read_single(dev, REG_PS_MEAN, &dev->ps_mean) != HW_I2C2_OK ||
        read_single(dev, REG_PS_WAIT, &dev->ps_wait) != HW_I2C2_OK) {
        return AP3216C_COMMUNICATION_FAILURE;
    }
    dev->mode = mode & MODE_MASK;
    dev->als_range = (als_config & ALS_RANGE_MASK) >> ALS_RANGE_SHIFT;

    /* This polling profile uses the documented default integration timing.
     * Report a retained non-default configuration instead of changing it. */
    if ((dev->ps_config & PS_INTEGRATION_MASK) != 0U ||
        (dev->ps_mean & PS_MEAN_MASK) != 0U ||
        (dev->ps_wait & PS_WAIT_MASK) != 0U) {
        return AP3216C_INVALID_CONFIGURATION;
    }
    if (dev->mode != MODE_CONTINUOUS) {
        if (dev->mode != MODE_OFF) {
            result = set_mode(dev, MODE_OFF);
            if (result != AP3216C_OK) {
                return result;
            }
        }
        result = set_mode(dev, MODE_CONTINUOUS);
        if (result != AP3216C_OK) {
            return result;
        }
    }
    dev->port.delay_ms(AP3216C_FIRST_CONVERSION_MS);
    dev->ready = true;
    return AP3216C_OK;
}

bool Ap3216c_EstimateLux(uint8_t range, uint8_t calibration, uint16_t raw,
                        uint32_t *lux_x10000)
{
    static const uint16_t scale_x10000[] = {3500U, 788U, 197U, 49U};
    if (lux_x10000 == NULL) {
        return false;
    }
    *lux_x10000 = 0U;
    if (range >= sizeof scale_x10000 / sizeof scale_x10000[0] ||
        calibration != ALS_CAL_UNITY || raw == UINT16_MAX) {
        return false;
    }
    *lux_x10000 = (uint32_t)raw * scale_x10000[range];
    return true;
}

/* The lower register latches its high partner. Retry the complete pair. */
static bool read_pair(Ap3216c *dev, uint8_t reg, uint8_t bytes[2],
                      Ap3216cChannel *channel)
{
    HwI2c2Result bus = HW_I2C2_OK;
    for (unsigned attempt = 0U; attempt < READ_ATTEMPTS; ++attempt) {
        bus = begin_access(dev, reg);
        if (bus != HW_I2C2_OK) {
            break;
        }
        bus = read_byte(dev, reg, &bytes[0]);
        if (bus == HW_I2C2_OK) {
            bus = read_byte(dev, (uint8_t)(reg + 1U), &bytes[1]);
        }
        end_access(dev);
        if (bus == HW_I2C2_OK) {
            channel->result = AP3216C_OK;
            return true;
        }
        if ((bus != HW_I2C2_BUSY && bus != HW_I2C2_TIMEOUT &&
             bus != HW_I2C2_NACK) || attempt + 1U == READ_ATTEMPTS) {
            break;
        }
        dev->port.delay_ms(RETRY_MS);
    }
    channel->result = AP3216C_COMMUNICATION_FAILURE;
    channel->bus_result = bus;
    return false;
}

static void read_als(Ap3216c *dev, Ap3216cSample *sample)
{
    uint8_t b[2];
    if (read_pair(dev, REG_ALS_LOW, b, &sample->als)) {
        sample->als.raw = ((uint16_t)b[1] << 8U) | b[0];
        sample->als_full_scale = sample->als.raw == UINT16_MAX;
        sample->lux_available = Ap3216c_EstimateLux(dev->als_range,
            dev->als_calibration, sample->als.raw, &sample->lux_x10000);
    }
}

static void read_ir(Ap3216c *dev, Ap3216cSample *sample)
{
    uint8_t b[2];
    if (read_pair(dev, REG_IR_LOW, b, &sample->ir)) {
        sample->ir_overflow = (b[0] & IR_OVERFLOW_FLAG) != 0U;
        if (sample->ir_overflow) {
            sample->ir.result = AP3216C_IR_OVERFLOW;
        } else {
            sample->ir.raw = ((uint16_t)b[1] << 2U) | (b[0] & IR_LOW_DATA_MASK);
        }
    }
}

static void read_ps(Ap3216c *dev, Ap3216cSample *sample)
{
    uint8_t b[2];
    if (read_pair(dev, REG_PS_LOW, b, &sample->ps)) {
        sample->ps_overflow = ((b[0] | b[1]) & PS_OVERFLOW_FLAG) != 0U;
        if (sample->ps_overflow) {
            sample->ps.result = AP3216C_IR_OVERFLOW;
        } else if (((b[0] ^ b[1]) & PS_OBJECT_FLAG) != 0U) {
            sample->ps.result = AP3216C_INVALID_RESPONSE;
        } else {
            sample->ps.raw = ((uint16_t)(b[1] & PS_HIGH_DATA_MASK) << 4U) |
                             (b[0] & PS_LOW_DATA_MASK);
            sample->object_detected = (b[1] & PS_OBJECT_FLAG) != 0U;
        }
    }
}

Ap3216cResult Ap3216c_Read(Ap3216c *dev, Ap3216cSample *sample)
{
    uint8_t mode;
    Ap3216cResult result;
    HwI2c2Result bus = HW_I2C2_OK;

    if (sample == NULL) {
        return AP3216C_INVALID_ARGUMENT;
    }
    *sample = (Ap3216cSample){0};
    if (dev == NULL) {
        result = AP3216C_INVALID_ARGUMENT;
    } else if (!dev->ready) {
        result = AP3216C_NOT_INITIALIZED;
    } else if ((bus = read_single(dev, REG_SYSTEM, &mode)) != HW_I2C2_OK) {
        result = AP3216C_COMMUNICATION_FAILURE;
    } else if ((mode & MODE_MASK) != MODE_CONTINUOUS) {
        dev->ready = false;
        result = AP3216C_INVALID_CONFIGURATION;
    } else {
        read_als(dev, sample);
        read_ps(dev, sample);
        read_ir(dev, sample);
        if (sample->als.result != AP3216C_OK) {
            return sample->als.result;
        }
        return sample->ps.result != AP3216C_OK ? sample->ps.result : sample->ir.result;
    }
    sample->als = (Ap3216cChannel){.result = result, .bus_result = bus};
    sample->ps = sample->als;
    sample->ir = sample->als;
    return result;
}

const char *Ap3216c_ResultName(Ap3216cResult result)
{
    switch (result) {
    case AP3216C_OK:                    return "OK";
    case AP3216C_INVALID_ARGUMENT:      return "INVALID_ARGUMENT";
    case AP3216C_NOT_INITIALIZED:       return "NOT_INITIALIZED";
    case AP3216C_COMMUNICATION_FAILURE: return "COMMUNICATION_FAILURE";
    case AP3216C_INVALID_CONFIGURATION: return "INVALID_CONFIGURATION";
    case AP3216C_INVALID_RESPONSE:     return "INVALID_RESPONSE";
    case AP3216C_IR_OVERFLOW:           return "IR_OVERFLOW";
    default:                           return "UNKNOWN";
    }
}

#else
typedef int desksense_ap3216c_disabled_t;
#endif
