#include "soft_i2c.h"

#include <stddef.h>

#define SOFT_I2C_SAFE_CYCLE_LIMIT 0x7FFFFFFFUL
#define SOFT_I2C_MAX_RECOVERY_PULSES 9U
#define SOFT_I2C_TIMER_STALL_SPIN_MARGIN 1024U

static bool SoftI2c_PortValid(const SoftI2c_Port *port)
{
    return (port != NULL) &&
           (port->scl_low != NULL) &&
           (port->scl_release != NULL) &&
           (port->scl_read != NULL) &&
           (port->sda_low != NULL) &&
           (port->sda_release != NULL) &&
           (port->sda_read != NULL) &&
           (port->cycles_now != NULL) &&
           (port->delay_cycles != NULL);
}

static bool SoftI2c_BusValid(const SoftI2c_Bus *bus)
{
    return (bus != NULL) && SoftI2c_PortValid(&bus->port) &&
           (bus->config.cycles_per_us != 0U);
}

static uint32_t SoftI2c_ToCycles(const SoftI2c_Bus *bus, uint32_t us)
{
    return us * bus->config.cycles_per_us;
}

static bool SoftI2c_Elapsed(uint32_t now, uint32_t start, uint32_t limit)
{
    return (uint32_t)(now - start) >= limit;
}

static bool SoftI2c_TransactionExpired(SoftI2c_Bus *bus)
{
    uint32_t now;

    if (!bus->transaction_active) {
        return false;
    }

    now = bus->port.cycles_now(bus->port.context);
    return SoftI2c_Elapsed(
        now, bus->transaction_start_cycles,
        SoftI2c_ToCycles(bus, bus->config.transaction_timeout_us));
}

static SoftI2c_Result SoftI2c_Delay(SoftI2c_Bus *bus, uint16_t us,
                                    bool enforce_transaction_timeout)
{
    if (enforce_transaction_timeout &&
        SoftI2c_TransactionExpired(bus)) {
        return SOFT_I2C_TIMEOUT;
    }

    if (!bus->port.delay_cycles(bus->port.context,
                                SoftI2c_ToCycles(bus, us))) {
        return SOFT_I2C_TIMER_UNAVAILABLE;
    }

    if (enforce_transaction_timeout &&
        SoftI2c_TransactionExpired(bus)) {
        return SOFT_I2C_TIMEOUT;
    }
    return SOFT_I2C_OK;
}

static SoftI2c_Result SoftI2c_WaitSclHigh(
    SoftI2c_Bus *bus, bool enforce_transaction_timeout)
{
    uint32_t stretch_start = bus->port.cycles_now(bus->port.context);
    uint32_t stretch_limit =
        SoftI2c_ToCycles(bus, bus->config.clock_stretch_timeout_us);
    uint32_t spin_limit =
        stretch_limit + SOFT_I2C_TIMER_STALL_SPIN_MARGIN;
    uint32_t spins = 0U;

    for (;;) {
        uint32_t now;

        if (bus->port.scl_read(bus->port.context)) {
            return SOFT_I2C_OK;
        }

        now = bus->port.cycles_now(bus->port.context);
        if (enforce_transaction_timeout &&
            SoftI2c_TransactionExpired(bus)) {
            return SOFT_I2C_TIMEOUT;
        }
        if (SoftI2c_Elapsed(now, stretch_start, stretch_limit)) {
            return SOFT_I2C_CLOCK_STRETCH_TIMEOUT;
        }
        if (++spins > spin_limit) {
            return SOFT_I2C_TIMER_UNAVAILABLE;
        }
        if (!bus->port.delay_cycles(bus->port.context, 1U)) {
            return SOFT_I2C_TIMER_UNAVAILABLE;
        }
    }
}

static SoftI2c_Result SoftI2c_RecoveryStop(SoftI2c_Bus *bus)
{
    SoftI2c_Result result;

    bus->port.scl_low(bus->port.context);
    bus->port.sda_low(bus->port.context);
    result = SoftI2c_Delay(bus, bus->config.half_period_us, false);

    bus->port.scl_release(bus->port.context);
    if (result == SOFT_I2C_OK) {
        result = SoftI2c_WaitSclHigh(bus, false);
    }
    if (result == SOFT_I2C_OK) {
        result = SoftI2c_Delay(bus, bus->config.half_period_us, false);
    }

    bus->port.sda_release(bus->port.context);
    if (result == SOFT_I2C_OK) {
        result = SoftI2c_Delay(bus, bus->config.half_period_us, false);
    }
    if (result != SOFT_I2C_OK) {
        return result;
    }

    return (bus->port.scl_read(bus->port.context) &&
            bus->port.sda_read(bus->port.context))
               ? SOFT_I2C_OK
               : SOFT_I2C_BUS_STUCK;
}

SoftI2c_Config SoftI2c_DefaultConfig(uint32_t cycles_per_us)
{
    SoftI2c_Config config = {
        cycles_per_us,
        5U,
        1000U,
        5000U,
        SOFT_I2C_MAX_RECOVERY_PULSES
    };
    return config;
}

SoftI2c_Result SoftI2c_Init(SoftI2c_Bus *bus, const SoftI2c_Port *port,
                            const SoftI2c_Config *config)
{
    uint64_t stretch_cycles;
    uint64_t transaction_cycles;
    uint64_t half_period_cycles;

    if ((bus == NULL) || !SoftI2c_PortValid(port) || (config == NULL) ||
        (config->cycles_per_us == 0U) || (config->half_period_us == 0U) ||
        (config->clock_stretch_timeout_us == 0U) ||
        (config->transaction_timeout_us == 0U) ||
        (config->recovery_pulse_limit > SOFT_I2C_MAX_RECOVERY_PULSES)) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }

    stretch_cycles = (uint64_t)config->clock_stretch_timeout_us *
                     config->cycles_per_us;
    transaction_cycles = (uint64_t)config->transaction_timeout_us *
                         config->cycles_per_us;
    half_period_cycles = (uint64_t)config->half_period_us *
                         config->cycles_per_us;
    if ((stretch_cycles > SOFT_I2C_SAFE_CYCLE_LIMIT) ||
        (transaction_cycles > SOFT_I2C_SAFE_CYCLE_LIMIT) ||
        (half_period_cycles > SOFT_I2C_SAFE_CYCLE_LIMIT)) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }

    bus->port = *port;
    bus->config = *config;
    bus->transaction_start_cycles = 0U;
    bus->transaction_active = false;
    return SOFT_I2C_OK;
}

SoftI2c_Result SoftI2c_CheckIdle(SoftI2c_Bus *bus)
{
    SoftI2c_Result result;

    if (!SoftI2c_BusValid(bus)) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }
    if (bus->transaction_active) {
        return SOFT_I2C_INVALID_STATE;
    }

    bus->port.scl_release(bus->port.context);
    bus->port.sda_release(bus->port.context);
    result = SoftI2c_Delay(bus, bus->config.half_period_us, false);
    if (result != SOFT_I2C_OK) {
        return result;
    }

    return (bus->port.scl_read(bus->port.context) &&
            bus->port.sda_read(bus->port.context))
               ? SOFT_I2C_OK
               : SOFT_I2C_BUS_BUSY;
}

SoftI2c_Result SoftI2c_RecoverBus(SoftI2c_Bus *bus)
{
    SoftI2c_Result result;
    uint8_t pulse;

    if (!SoftI2c_BusValid(bus)) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }
    if (bus->transaction_active) {
        return SOFT_I2C_INVALID_STATE;
    }

    bus->port.sda_release(bus->port.context);
    bus->port.scl_release(bus->port.context);
    result = SoftI2c_WaitSclHigh(bus, false);
    if (result != SOFT_I2C_OK) {
        return result;
    }
    if (bus->port.sda_read(bus->port.context)) {
        return SOFT_I2C_OK;
    }

    for (pulse = 0U; pulse < bus->config.recovery_pulse_limit; ++pulse) {
        bus->port.scl_low(bus->port.context);
        result = SoftI2c_Delay(bus, bus->config.half_period_us, false);
        if (result != SOFT_I2C_OK) {
            return result;
        }

        bus->port.scl_release(bus->port.context);
        result = SoftI2c_WaitSclHigh(bus, false);
        if (result != SOFT_I2C_OK) {
            return result;
        }
        result = SoftI2c_Delay(bus, bus->config.half_period_us, false);
        if (result != SOFT_I2C_OK) {
            return result;
        }

        if (bus->port.sda_read(bus->port.context)) {
            return SoftI2c_RecoveryStop(bus);
        }
    }

    bus->port.sda_release(bus->port.context);
    bus->port.scl_release(bus->port.context);
    return SOFT_I2C_BUS_STUCK;
}

SoftI2c_Result SoftI2c_Start(SoftI2c_Bus *bus)
{
    SoftI2c_Result result = SoftI2c_CheckIdle(bus);

    if (result != SOFT_I2C_OK) {
        return result;
    }

    bus->transaction_active = true;
    bus->transaction_start_cycles = bus->port.cycles_now(bus->port.context);
    bus->port.sda_release(bus->port.context);
    bus->port.scl_release(bus->port.context);

    result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
    if (result == SOFT_I2C_OK) {
        result = SoftI2c_WaitSclHigh(bus, true);
    }
    if ((result == SOFT_I2C_OK) &&
        !bus->port.sda_read(bus->port.context)) {
        result = SOFT_I2C_BUS_BUSY;
    }
    if (result != SOFT_I2C_OK) {
        bus->transaction_active = false;
        bus->port.sda_release(bus->port.context);
        bus->port.scl_release(bus->port.context);
        return result;
    }

    bus->port.sda_low(bus->port.context);
    result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
    if (result != SOFT_I2C_OK) {
        bus->transaction_active = false;
        bus->port.sda_release(bus->port.context);
        bus->port.scl_release(bus->port.context);
        return result;
    }

    bus->port.scl_low(bus->port.context);
    result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
    if (result != SOFT_I2C_OK) {
        (void)SoftI2c_Stop(bus);
        return result;
    }
    return SOFT_I2C_OK;
}

SoftI2c_Result SoftI2c_RepeatedStart(SoftI2c_Bus *bus)
{
    SoftI2c_Result result;

    if (!SoftI2c_BusValid(bus)) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }
    if (!bus->transaction_active) {
        return SOFT_I2C_INVALID_STATE;
    }

    bus->port.sda_release(bus->port.context);
    result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
    if (result != SOFT_I2C_OK) {
        return result;
    }

    bus->port.scl_release(bus->port.context);
    result = SoftI2c_WaitSclHigh(bus, true);
    if (result != SOFT_I2C_OK) {
        return result;
    }
    if (!bus->port.sda_read(bus->port.context)) {
        return SOFT_I2C_BUS_STUCK;
    }

    result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
    if (result != SOFT_I2C_OK) {
        return result;
    }
    bus->port.sda_low(bus->port.context);
    result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
    bus->port.scl_low(bus->port.context);
    if (result != SOFT_I2C_OK) {
        return result;
    }
    return SoftI2c_Delay(bus, bus->config.half_period_us, true);
}

SoftI2c_Result SoftI2c_Stop(SoftI2c_Bus *bus)
{
    SoftI2c_Result result;
    SoftI2c_Result final_delay;

    if (!SoftI2c_BusValid(bus)) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }
    if (!bus->transaction_active) {
        return SOFT_I2C_INVALID_STATE;
    }

    bus->port.scl_low(bus->port.context);
    bus->port.sda_low(bus->port.context);
    result = SoftI2c_Delay(bus, bus->config.half_period_us, false);

    bus->port.scl_release(bus->port.context);
    if (result == SOFT_I2C_OK) {
        result = SoftI2c_WaitSclHigh(bus, false);
    }
    if (result == SOFT_I2C_OK) {
        result = SoftI2c_Delay(bus, bus->config.half_period_us, false);
    }

    bus->port.sda_release(bus->port.context);
    final_delay = SoftI2c_Delay(bus, bus->config.half_period_us, false);
    bus->transaction_active = false;

    if (result != SOFT_I2C_OK) {
        return result;
    }
    if (final_delay != SOFT_I2C_OK) {
        return final_delay;
    }
    return (bus->port.scl_read(bus->port.context) &&
            bus->port.sda_read(bus->port.context))
               ? SOFT_I2C_OK
               : SOFT_I2C_BUS_STUCK;
}

SoftI2c_Result SoftI2c_WriteByte(SoftI2c_Bus *bus, uint8_t value)
{
    SoftI2c_Result result;
    SoftI2c_Result ack_delay;
    uint8_t mask;

    if (!SoftI2c_BusValid(bus)) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }
    if (!bus->transaction_active) {
        return SOFT_I2C_INVALID_STATE;
    }

    for (mask = 0x80U; mask != 0U; mask >>= 1U) {
        if (SoftI2c_TransactionExpired(bus)) {
            return SOFT_I2C_TIMEOUT;
        }
        if ((value & mask) != 0U) {
            bus->port.sda_release(bus->port.context);
        } else {
            bus->port.sda_low(bus->port.context);
        }

        result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
        if (result != SOFT_I2C_OK) {
            return result;
        }
        bus->port.scl_release(bus->port.context);
        result = SoftI2c_WaitSclHigh(bus, true);
        if (result != SOFT_I2C_OK) {
            return result;
        }

        result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
        bus->port.scl_low(bus->port.context);
        if (result != SOFT_I2C_OK) {
            return result;
        }
    }

    bus->port.sda_release(bus->port.context);
    result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
    if (result != SOFT_I2C_OK) {
        return result;
    }

    bus->port.scl_release(bus->port.context);
    result = SoftI2c_WaitSclHigh(bus, true);
    if (result != SOFT_I2C_OK) {
        return result;
    }
    result = bus->port.sda_read(bus->port.context)
                 ? SOFT_I2C_DATA_NACK
                 : SOFT_I2C_OK;

    ack_delay = SoftI2c_Delay(bus, bus->config.half_period_us, true);
    bus->port.scl_low(bus->port.context);
    return (ack_delay == SOFT_I2C_OK) ? result : ack_delay;
}

SoftI2c_Result SoftI2c_ReadByte(SoftI2c_Bus *bus, bool acknowledge,
                                uint8_t *value)
{
    SoftI2c_Result result;
    uint8_t received = 0U;
    uint8_t bit;

    if (!SoftI2c_BusValid(bus) || (value == NULL)) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }
    if (!bus->transaction_active) {
        return SOFT_I2C_INVALID_STATE;
    }

    bus->port.sda_release(bus->port.context);
    for (bit = 0U; bit < 8U; ++bit) {
        result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
        if (result != SOFT_I2C_OK) {
            return result;
        }

        bus->port.scl_release(bus->port.context);
        result = SoftI2c_WaitSclHigh(bus, true);
        if (result != SOFT_I2C_OK) {
            return result;
        }

        received = (uint8_t)(received << 1U);
        if (bus->port.sda_read(bus->port.context)) {
            received |= 1U;
        }

        result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
        bus->port.scl_low(bus->port.context);
        if (result != SOFT_I2C_OK) {
            return result;
        }
    }

    if (acknowledge) {
        bus->port.sda_low(bus->port.context);
    } else {
        bus->port.sda_release(bus->port.context);
    }

    result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
    if (result != SOFT_I2C_OK) {
        bus->port.sda_release(bus->port.context);
        return result;
    }

    bus->port.scl_release(bus->port.context);
    result = SoftI2c_WaitSclHigh(bus, true);
    if (result != SOFT_I2C_OK) {
        bus->port.sda_release(bus->port.context);
        return result;
    }

    result = SoftI2c_Delay(bus, bus->config.half_period_us, true);
    bus->port.scl_low(bus->port.context);
    bus->port.sda_release(bus->port.context);
    if (result != SOFT_I2C_OK) {
        return result;
    }

    *value = received;
    return SOFT_I2C_OK;
}

SoftI2c_Result SoftI2c_ProbeAddress(SoftI2c_Bus *bus, uint8_t address7)
{
    SoftI2c_Result result;
    SoftI2c_Result stop_result;

    if (!SoftI2c_BusValid(bus) || (address7 > 0x7FU)) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }

    result = SoftI2c_Start(bus);
    if (result != SOFT_I2C_OK) {
        return result;
    }

    result = SoftI2c_WriteByte(bus, (uint8_t)(address7 << 1U));
    if (result == SOFT_I2C_DATA_NACK) {
        result = SOFT_I2C_ADDRESS_NACK;
    }

    stop_result = SoftI2c_Stop(bus);
    return (stop_result == SOFT_I2C_OK) ? result : stop_result;
}

const char *SoftI2c_ResultName(SoftI2c_Result result)
{
    switch (result) {
    case SOFT_I2C_OK:
        return "OK";
    case SOFT_I2C_INVALID_ARGUMENT:
        return "INVALID_ARGUMENT";
    case SOFT_I2C_INVALID_STATE:
        return "INVALID_STATE";
    case SOFT_I2C_BUS_BUSY:
        return "BUS_BUSY";
    case SOFT_I2C_ADDRESS_NACK:
        return "ADDRESS_NACK";
    case SOFT_I2C_DATA_NACK:
        return "DATA_NACK";
    case SOFT_I2C_TIMEOUT:
        return "TRANSACTION_TIMEOUT";
    case SOFT_I2C_CLOCK_STRETCH_TIMEOUT:
        return "CLOCK_STRETCH_TIMEOUT";
    case SOFT_I2C_BUS_STUCK:
        return "BUS_STUCK";
    case SOFT_I2C_TIMER_UNAVAILABLE:
        return "TIMER_UNAVAILABLE";
    default:
        return "UNKNOWN";
    }
}
