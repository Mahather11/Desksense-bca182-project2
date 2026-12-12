#if defined(DESKSENSE_STEP2_ICM20608_BUILD) || defined(DESKSENSE_MOTION_TASK_BUILD)

#include "icm20608.h"

#include <math.h>
#include <stddef.h>

/* InvenSense RM-000030 Rev 1.0, register map and sections 3.6 through 3.28. */
enum {
    REG_SMPLRT_DIV = 0x19U, REG_CONFIG = 0x1AU,
    REG_GYRO_CONFIG = 0x1BU, REG_ACCEL_CONFIG = 0x1CU,
    REG_ACCEL_CONFIG2 = 0x1DU, REG_LP_MODE_CFG = 0x1EU,
    REG_FIFO_EN = 0x23U, REG_INT_PIN_CFG = 0x37U, REG_INT_ENABLE = 0x38U,
    REG_INT_STATUS = 0x3AU, REG_ACCEL_XOUT_H = 0x3BU,
    REG_USER_CTRL = 0x6AU, REG_PWR1 = 0x6BU, REG_PWR2 = 0x6CU, REG_WHO_AM_I = 0x75U,
    RESET_BIT = 0x80U, DATA_READY = 0x01U, WAKE_CLOCK = 0x01U,
    WAKE_DELAY_MS = 6U, SETTLE_MS = 100U, READY_POLLS = 8U,
    FRAME_ATTEMPTS = 2U, RETRY_DELAY_MS = 2U,
    ACCEL_LSB_PER_G = 16384U, GYRO_LSB_PER_DPS = 131U
};

typedef struct { uint8_t reg, value, mask; } Setting;

static const Setting profile[] = {
    {REG_SMPLRT_DIV,    9U, 0xFFU},
    {REG_CONFIG,        6U, 0x7FU},
    {REG_GYRO_CONFIG,   0U, 0xFBU},
    {REG_ACCEL_CONFIG,  0U, 0xF8U},
    {REG_ACCEL_CONFIG2, 6U, 0x3FU}
};

/* The data-ready source may remain enabled across an MCU-only reset. */
static const Setting disabled_features[] = {
    {REG_LP_MODE_CFG, 0U, 0x80U},
    {REG_FIFO_EN,     0U, 0xF8U},
    {REG_INT_PIN_CFG, 0U, 0x14U},
    {REG_INT_ENABLE,  0U, 0xF4U},
    {REG_USER_CTRL,   0U, 0x55U}
};

const Icm20608MotionConfig Icm20608_DefaultMotion = {
    0.15f, 0.08f, 15.0f, 8.0f, 2U, 3U
};

static Icm20608Result bus_status(HwI2c2Result bus)
{
    if (bus == HW_I2C2_OK) {
        return ICM20608_OK;
    }
    return bus == HW_I2C2_TIMEOUT ? ICM20608_TIMEOUT : ICM20608_COMMUNICATION_FAILURE;
}

#if defined(DESKSENSE_MOTION_TASK_BUILD)
#define PORT_CONTEXT(dev) (dev)->port.context,

static Icm20608Result begin_access(Icm20608 *dev)
{
    return dev->port.begin(dev->port.context);
}

static void end_access(Icm20608 *dev)
{
    dev->port.end(dev->port.context);
}

static bool wait_ms(Icm20608 *dev, uint32_t ms)
{
    return dev->port.delay_ms(dev->port.context, ms);
}

static bool reserve(Icm20608 *dev, unsigned count)
{
    return dev->port.reserve(dev->port.context, count);
}
#else
#define PORT_CONTEXT(dev)
#define begin_access(dev) ICM20608_OK
#define end_access(dev) ((void)0)
#define wait_ms(dev, ms) ((dev)->port.delay_ms(ms), true)
#define reserve(dev, count) true
#endif

static Icm20608Result read_reg(Icm20608 *dev, uint8_t reg, uint8_t *buf, uint16_t len)
{
    dev->last_reg = reg;
    dev->bus_result = dev->port.read(PORT_CONTEXT(dev) ICM20608_ADDRESS7, reg, buf, len);
    return bus_status(dev->bus_result);
}

static Icm20608Result write_reg(Icm20608 *dev, uint8_t reg, uint8_t value)
{
    dev->last_reg = reg;
    dev->bus_result = dev->port.write(PORT_CONTEXT(dev) ICM20608_ADDRESS7, reg, &value, 1U);
    return bus_status(dev->bus_result);
}

static Icm20608Result compare_reg(Icm20608 *dev, Setting s, uint8_t value)
{
    dev->last_reg = s.reg;
    dev->expected = s.value;
    dev->readback = value;
    dev->compare_mask = s.mask;
    return (value & s.mask) == s.value ? ICM20608_OK : ICM20608_CONFIG_MISMATCH;
}

static Icm20608Result verify_reg(Icm20608 *dev, Setting s)
{
    uint8_t actual;
    Icm20608Result result = read_reg(dev, s.reg, &actual, 1U);
    return result == ICM20608_OK ? compare_reg(dev, s, actual) : result;
}

#if defined(DESKSENSE_MOTION_TASK_BUILD)
static Icm20608Result read_single(Icm20608 *dev, uint8_t reg, uint8_t *buf, uint16_t len)
{
    Icm20608Result result = begin_access(dev);
    if (result == ICM20608_OK) {
        result = read_reg(dev, reg, buf, len);
        end_access(dev);
    }
    return result;
}

static Icm20608Result write_single(Icm20608 *dev, uint8_t reg, uint8_t value)
{
    Icm20608Result result = begin_access(dev);
    if (result == ICM20608_OK) {
        result = write_reg(dev, reg, value);
        end_access(dev);
    }
    return result;
}

static Icm20608Result verify_single(Icm20608 *dev, Setting setting)
{
    uint8_t actual;
    const Icm20608Result result = read_single(dev, setting.reg, &actual, 1U);
    return result == ICM20608_OK ? compare_reg(dev, setting, actual) : result;
}
#else
#define read_single read_reg
#define write_single write_reg
#define verify_single verify_reg
#endif

static Icm20608Result write_verify(Icm20608 *dev, Setting s)
{
    Icm20608Result result = begin_access(dev);
    if (result != ICM20608_OK) {
        return result;
    }
    result = write_reg(dev, s.reg, s.value);
    if (result == ICM20608_OK) {
        result = verify_reg(dev, s);
    }
    end_access(dev);
    return result;
}

Icm20608Result Icm20608_Init(Icm20608 *dev, const Icm20608Port *port)
{
    uint8_t value;
    Icm20608Result result;
    if (dev == NULL) {
        return ICM20608_INVALID_ARGUMENT;
    }
    dev->ready = false;
    dev->id_read = false;
    if (port == NULL || port->read == NULL || port->write == NULL ||
        port->delay_ms == NULL
#if defined(DESKSENSE_MOTION_TASK_BUILD)
        || port->begin == NULL || port->end == NULL || port->reserve == NULL
#endif
    ) {
        return ICM20608_INVALID_ARGUMENT;
    }
    const Icm20608Port callbacks = *port;
    *dev = (Icm20608){.port = callbacks};

    result = read_single(dev, REG_WHO_AM_I, &value, 1U);
    if (result != ICM20608_OK) {
        return result;
    }
    dev->id_read = true;
    dev->who_am_i = value;
    if (value != ICM20608_EXPECTED_ID) {
        return ICM20608_ID_MISMATCH;
    }
    result = read_single(dev, REG_PWR1, &value, 1U);
    if (result != ICM20608_OK) {
        return result;
    }
    if ((value & RESET_BIT) != 0U) {
        return ICM20608_INIT_FAILED;
    }
    for (unsigned i = 0U; i < sizeof disabled_features / sizeof disabled_features[0]; ++i) {
        result = verify_single(dev, disabled_features[i]);
        if (result != ICM20608_OK) {
            return result;
        }
    }
    result = write_single(dev, REG_PWR1, WAKE_CLOCK);
    if (result != ICM20608_OK) {
        return result;
    }
    if (!wait_ms(dev, WAKE_DELAY_MS)) {
        return ICM20608_BUDGET_EXHAUSTED;
    }
    result = verify_single(dev, (Setting){REG_PWR1, WAKE_CLOCK, 0xFFU});
    if (result != ICM20608_OK) {
        return result;
    }
    result = write_verify(dev, (Setting){REG_PWR2, 0U, 0xBFU});
    if (result != ICM20608_OK) {
        return result;
    }
    for (unsigned i = 0U; i < sizeof profile / sizeof profile[0]; ++i) {
        result = write_verify(dev, profile[i]);
        if (result != ICM20608_OK) {
            return result;
        }
    }
    /* RM-000030 ties INT_STATUS bit 0 to this event. The MCU polls over I2C. */
    result = write_verify(dev, (Setting){REG_INT_ENABLE, DATA_READY, 0xF5U});
    if (result != ICM20608_OK) {
        return result;
    }
    if (!wait_ms(dev, SETTLE_MS)) {
        return ICM20608_BUDGET_EXHAUSTED;
    }
    dev->ready = true;
    return ICM20608_OK;
}

float Icm20608_Magnitude(const float axis[3])
{
    if (axis == NULL) {
        return NAN;
    }
    return sqrtf(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
}

static int16_t signed_word(const uint8_t *bytes)
{
    const uint16_t u = ((uint16_t)bytes[0] << 8U) | bytes[1];
    return (int16_t)(u <= INT16_MAX ? (int32_t)u : (int32_t)u - 65536);
}

static bool rail(int16_t value)
{
    return value == INT16_MIN || value == INT16_MAX;
}

Icm20608Result Icm20608_Decode(const uint8_t *frame, uint16_t len,
                              Icm20608Sample *sample)
{
    bool clipped = false;
    if (sample == NULL) {
        return ICM20608_INVALID_ARGUMENT;
    }
    *sample = (Icm20608Sample){0};
    if (frame == NULL || len != ICM20608_FRAME_BYTES) {
        return ICM20608_INVALID_ARGUMENT;
    }
    sample->raw_available = true;
    sample->temp_raw = signed_word(&frame[6]);
    for (unsigned i = 0U; i < 3U; ++i) {
        sample->accel_raw[i] = signed_word(&frame[2U * i]);
        sample->gyro_raw[i] = signed_word(&frame[8U + 2U * i]);
        clipped |= rail(sample->accel_raw[i]) || rail(sample->gyro_raw[i]);
    }
    if (clipped) {
        return ICM20608_CLIPPED;
    }
    for (unsigned i = 0U; i < 3U; ++i) {
        sample->accel_g[i] = (float)sample->accel_raw[i] / ACCEL_LSB_PER_G;
        sample->gyro_dps[i] = (float)sample->gyro_raw[i] / GYRO_LSB_PER_DPS;
    }
    sample->die_temp_c = (float)sample->temp_raw / 326.8f + 25.0f;
    sample->accel_mag_g = Icm20608_Magnitude(sample->accel_g);
    sample->gyro_mag_dps = Icm20608_Magnitude(sample->gyro_dps);
    return ICM20608_OK;
}

static Icm20608Result read_fresh_frame(Icm20608 *dev, uint8_t frame[ICM20608_FRAME_BYTES])
{
    uint8_t status;
    /* Clear any previous conversion. Poll for an update after this read. */
    Icm20608Result result = read_single(dev, REG_INT_STATUS, &status, 1U);
    if (result != ICM20608_OK) {
        return result;
    }
    for (unsigned poll = 0U; poll < READY_POLLS; ++poll) {
        if (!wait_ms(dev, RETRY_DELAY_MS)) {
            return ICM20608_BUDGET_EXHAUSTED;
        }
        result = begin_access(dev);
        if (result != ICM20608_OK) {
            return result;
        }
        result = read_reg(dev, REG_INT_STATUS, &status, 1U);
        if (result != ICM20608_OK) {
            end_access(dev);
            return result;
        }
        if ((status & DATA_READY) != 0U) {
            /* Do not start the burst without room for its status post-check. */
            if (!reserve(dev, 2U)) {
                end_access(dev);
                return ICM20608_BUDGET_EXHAUSTED;
            }
            result = read_reg(dev, REG_ACCEL_XOUT_H, frame, ICM20608_FRAME_BYTES);
            if (result != ICM20608_OK) {
                end_access(dev);
                return result;
            }
            /* Discard the frame if a conversion may have crossed the burst. */
            result = read_reg(dev, REG_INT_STATUS, &status, 1U);
            end_access(dev);
            if (result != ICM20608_OK) {
                return result;
            }
            return (status & DATA_READY) != 0U ? ICM20608_FRAME_OVERRUN : ICM20608_OK;
        }
        end_access(dev);
    }
    return ICM20608_DATA_NOT_READY;
}

Icm20608Result Icm20608_Read(Icm20608 *dev, Icm20608Sample *sample)
{
    uint8_t settings[sizeof profile / sizeof profile[0]];
    uint8_t frame[ICM20608_FRAME_BYTES];
    Icm20608Result result;

    if (sample == NULL) {
        return ICM20608_INVALID_ARGUMENT;
    }
    *sample = (Icm20608Sample){0};
    if (dev == NULL) {
        return ICM20608_INVALID_ARGUMENT;
    }
    if (!dev->ready) {
        return ICM20608_NOT_INITIALIZED;
    }
    result = read_single(dev, REG_SMPLRT_DIV, settings, sizeof settings);
    if (result != ICM20608_OK) {
        return result;
    }
    for (unsigned i = 0U; i < sizeof settings; ++i) {
        result = compare_reg(dev, profile[i], settings[i]);
        if (result != ICM20608_OK) {
            dev->ready = false;
            return result;
        }
    }
    for (unsigned i = 0U; i < FRAME_ATTEMPTS; ++i) {
        result = read_fresh_frame(dev, frame);
        if (result == ICM20608_OK) {
            return Icm20608_Decode(frame, sizeof frame, sample);
        }
        if (result != ICM20608_FRAME_OVERRUN && result != ICM20608_TIMEOUT &&
            !(result == ICM20608_COMMUNICATION_FAILURE &&
              (dev->bus_result == HW_I2C2_BUSY || dev->bus_result == HW_I2C2_NACK))) {
            break;
        }
        if (i + 1U < FRAME_ATTEMPTS && !wait_ms(dev, RETRY_DELAY_MS)) {
            return ICM20608_BUDGET_EXHAUSTED;
        }
    }
    return result;
}

bool Icm20608_UpdateMotion(Icm20608Motion *state, const Icm20608MotionConfig *cfg,
                           float accel_mag_g, float gyro_mag_dps)
{
    if (state == NULL) {
        return false;
    }
    if (cfg == NULL || cfg->enter_samples == 0U || cfg->exit_samples == 0U ||
        !isfinite(cfg->accel_enter_g) || !isfinite(cfg->accel_exit_g) ||
        !isfinite(cfg->gyro_enter_dps) || !isfinite(cfg->gyro_exit_dps) ||
        !isfinite(accel_mag_g) || !isfinite(gyro_mag_dps) ||
        accel_mag_g < 0.0f || gyro_mag_dps < 0.0f ||
        !(cfg->accel_exit_g >= 0.0f && cfg->accel_enter_g > cfg->accel_exit_g &&
          cfg->gyro_exit_dps >= 0.0f && cfg->gyro_enter_dps > cfg->gyro_exit_dps)) {
        *state = (Icm20608Motion){0};
        return false;
    }
    const float delta_g = fabsf(accel_mag_g - 1.0f);
    const bool crossing = state->active
        ? delta_g <= cfg->accel_exit_g && gyro_mag_dps <= cfg->gyro_exit_dps
        : delta_g >= cfg->accel_enter_g || gyro_mag_dps >= cfg->gyro_enter_dps;
    const uint8_t needed = state->active ? cfg->exit_samples : cfg->enter_samples;
    if (!crossing) {
        state->consecutive = 0U;
    } else if (state->consecutive >= needed - 1U) {
        state->active = !state->active;
        state->consecutive = 0U;
    } else {
        ++state->consecutive;
    }
    return state->active;
}

const char *Icm20608_ResultName(Icm20608Result result)
{
    switch (result) {
    case ICM20608_OK:                    return "OK";
    case ICM20608_INVALID_ARGUMENT:      return "INVALID_ARGUMENT";
    case ICM20608_ID_MISMATCH:           return "ID_MISMATCH";
    case ICM20608_INIT_FAILED:           return "INIT_FAILED";
    case ICM20608_CONFIG_MISMATCH:       return "CONFIG_MISMATCH";
    case ICM20608_NOT_INITIALIZED:       return "NOT_INITIALIZED";
    case ICM20608_DATA_NOT_READY:        return "DATA_NOT_READY";
    case ICM20608_FRAME_OVERRUN:         return "FRAME_OVERRUN";
    case ICM20608_COMMUNICATION_FAILURE: return "COMMUNICATION_FAILURE";
    case ICM20608_TIMEOUT:              return "TIMEOUT";
    case ICM20608_CLIPPED:              return "CLIPPED";
#if defined(DESKSENSE_MOTION_TASK_BUILD)
    case ICM20608_BUDGET_EXHAUSTED:     return "BUDGET_EXHAUSTED";
    case ICM20608_MUTEX_UNAVAILABLE:    return "MUTEX_UNAVAILABLE";
#endif
    default:                            return "UNKNOWN";
    }
}

#else
typedef int desksense_icm20608_disabled_t;
#endif
