#include "soft_i2c.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                     \
    do {                                                                     \
        ++checks;                                                            \
        if (!(condition)) {                                                  \
            ++failures;                                                      \
            (void)printf("FAIL line %d: %s\n", __LINE__, #condition);       \
        }                                                                    \
    } while (0)

typedef struct {
    uint32_t cycles;
    bool scl_released;
    bool sda_released;
    bool hold_scl_low;
    bool hold_sda_low;
    bool acknowledge;
    bool read_mode;
    bool fail_delay;
    uint8_t read_value;
    uint8_t read_bits;
    uint8_t rising_edges;
    uint8_t ack_edges;
    uint8_t master_ack_edges;
    uint8_t master_nack_edges;
    uint8_t release_sda_after;
    uint8_t captured_bytes[2];
    uint8_t captured_bits;
    uint8_t captured_count;
    unsigned starts;
    unsigned stops;
} MockBus;

static unsigned checks;
static unsigned failures;

static void Mock_SclLow(void *context)
{
    ((MockBus *)context)->scl_released = false;
}

static void Mock_SclRelease(void *context)
{
    MockBus *mock = (MockBus *)context;
    uint8_t bit_index;

    if (mock->scl_released) {
        return;
    }

    mock->scl_released = true;
    ++mock->rising_edges;

    if (mock->read_mode && mock->sda_released &&
        (mock->read_bits < 8U)) {
        ++mock->read_bits;
    } else if (mock->read_mode && (mock->read_bits == 8U)) {
        if (mock->sda_released) {
            ++mock->master_nack_edges;
        } else {
            ++mock->master_ack_edges;
        }
    } else if (!mock->read_mode && (mock->rising_edges <= 18U)) {
        bit_index = (uint8_t)((mock->rising_edges - 1U) % 9U);
        if ((bit_index < 8U) && (mock->captured_count < 2U)) {
            mock->captured_bytes[mock->captured_count] =
                (uint8_t)((mock->captured_bytes[mock->captured_count] << 1U) |
                          (mock->sda_released ? 1U : 0U));
            ++mock->captured_bits;
            if (mock->captured_bits == 8U) {
                mock->captured_bits = 0U;
                ++mock->captured_count;
            }
        } else if (bit_index == 8U) {
            ++mock->ack_edges;
        }
    }
}

static bool Mock_SclRead(void *context)
{
    MockBus *mock = (MockBus *)context;
    return mock->scl_released && !mock->hold_scl_low;
}

static void Mock_SdaLow(void *context)
{
    MockBus *mock = (MockBus *)context;

    if (mock->scl_released && mock->sda_released) {
        ++mock->starts;
    }
    mock->sda_released = false;
}

static void Mock_SdaRelease(void *context)
{
    MockBus *mock = (MockBus *)context;

    if (mock->scl_released && !mock->sda_released) {
        ++mock->stops;
    }
    mock->sda_released = true;
}

static bool Mock_SdaRead(void *context)
{
    MockBus *mock = (MockBus *)context;
    uint8_t read_bit;

    if (!mock->sda_released) {
        return false;
    }
    if (mock->hold_sda_low &&
        ((mock->release_sda_after == 0U) ||
         (mock->rising_edges < mock->release_sda_after))) {
        return false;
    }
    if (mock->read_mode && (mock->read_bits > 0U) &&
        (mock->read_bits <= 8U) && (mock->rising_edges <= 8U)) {
        read_bit = (uint8_t)(8U - mock->read_bits);
        return (mock->read_value & (uint8_t)(1U << read_bit)) != 0U;
    }
    if (mock->acknowledge && mock->scl_released &&
        (mock->rising_edges > 0U) &&
        ((mock->rising_edges % 9U) == 0U)) {
        return false;
    }
    return true;
}

static uint32_t Mock_CyclesNow(void *context)
{
    MockBus *mock = (MockBus *)context;
    return mock->cycles++;
}

static bool Mock_DelayCycles(void *context, uint32_t cycles)
{
    MockBus *mock = (MockBus *)context;
    mock->cycles += cycles;
    return !mock->fail_delay;
}

static SoftI2c_Result Mock_InitBus(MockBus *mock, SoftI2c_Bus *bus)
{
    SoftI2c_Port port;
    SoftI2c_Config config;

    memset(mock, 0, sizeof(*mock));
    mock->scl_released = true;
    mock->sda_released = true;
    mock->acknowledge = true;

    port.context = mock;
    port.scl_low = Mock_SclLow;
    port.scl_release = Mock_SclRelease;
    port.scl_read = Mock_SclRead;
    port.sda_low = Mock_SdaLow;
    port.sda_release = Mock_SdaRelease;
    port.sda_read = Mock_SdaRead;
    port.cycles_now = Mock_CyclesNow;
    port.delay_cycles = Mock_DelayCycles;

    config = SoftI2c_DefaultConfig(1U);
    config.half_period_us = 2U;
    config.clock_stretch_timeout_us = 5U;
    config.transaction_timeout_us = 1500U;
    return SoftI2c_Init(bus, &port, &config);
}

static void TestAddressAckNackAndByteOrder(void)
{
    MockBus mock;
    SoftI2c_Bus bus;

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    CHECK(SoftI2c_CheckIdle(&bus) == SOFT_I2C_OK);
    CHECK(SoftI2c_ProbeAddress(&bus, 0x38U) == SOFT_I2C_OK);
    CHECK(mock.captured_bytes[0] == 0x70U);
    CHECK((mock.starts == 1U) && (mock.stops > 0U) &&
          !bus.transaction_active);

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    mock.acknowledge = false;
    CHECK(SoftI2c_ProbeAddress(&bus, 0x38U) == SOFT_I2C_ADDRESS_NACK);
    CHECK(mock.stops > 0U);

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    mock.acknowledge = false;
    CHECK(SoftI2c_Start(&bus) == SOFT_I2C_OK);
    CHECK(SoftI2c_WriteByte(&bus, 0x55U) == SOFT_I2C_DATA_NACK);
    CHECK(SoftI2c_Stop(&bus) == SOFT_I2C_OK);

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    CHECK(SoftI2c_Start(&bus) == SOFT_I2C_OK);
    CHECK(SoftI2c_WriteByte(&bus, 0xA5U) == SOFT_I2C_OK);
    CHECK(mock.captured_bytes[0] == 0xA5U);
    CHECK(SoftI2c_RepeatedStart(&bus) == SOFT_I2C_OK);
    CHECK(SoftI2c_Stop(&bus) == SOFT_I2C_OK);
    CHECK(mock.starts == 2U);
}

static void TestReadAckAndStop(void)
{
    MockBus mock;
    SoftI2c_Bus bus;
    uint8_t value = 0U;

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    mock.read_mode = true;
    mock.read_value = 0x96U;
    CHECK(SoftI2c_Start(&bus) == SOFT_I2C_OK);
    CHECK(SoftI2c_ReadByte(&bus, true, &value) == SOFT_I2C_OK);
    CHECK(value == 0x96U);
    CHECK(SoftI2c_Stop(&bus) == SOFT_I2C_OK);
}

static void TestTimerTimeoutAndWraparound(void)
{
    MockBus mock;
    SoftI2c_Bus bus;
    SoftI2c_Config config;

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    mock.fail_delay = true;
    CHECK(SoftI2c_Start(&bus) == SOFT_I2C_TIMER_UNAVAILABLE);

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    mock.hold_scl_low = true;
    CHECK(SoftI2c_RecoverBus(&bus) == SOFT_I2C_CLOCK_STRETCH_TIMEOUT);

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    config = SoftI2c_DefaultConfig(1U);
    config.half_period_us = 2U;
    config.clock_stretch_timeout_us = 5U;
    config.transaction_timeout_us = 3U;
    CHECK(SoftI2c_Init(&bus, &bus.port, &config) == SOFT_I2C_OK);
    CHECK(SoftI2c_Start(&bus) == SOFT_I2C_TIMEOUT);
    CHECK(!bus.transaction_active);

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    mock.cycles = 0xFFFFFFF0UL;
    CHECK(SoftI2c_Start(&bus) == SOFT_I2C_OK);
    CHECK(SoftI2c_WriteByte(&bus, 0x55U) == SOFT_I2C_OK);
    CHECK(SoftI2c_Stop(&bus) == SOFT_I2C_OK);
    CHECK(mock.cycles < 0x1000U);
}

static void TestBusBusyAndRecoveryBounds(void)
{
    MockBus mock;
    SoftI2c_Bus bus;

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    mock.hold_sda_low = true;
    mock.release_sda_after = 4U;
    CHECK(SoftI2c_CheckIdle(&bus) == SOFT_I2C_BUS_BUSY);
    CHECK(SoftI2c_RecoverBus(&bus) == SOFT_I2C_OK);
    CHECK(mock.rising_edges >= 4U);

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    mock.hold_sda_low = true;
    CHECK(SoftI2c_RecoverBus(&bus) == SOFT_I2C_BUS_STUCK);
    CHECK(mock.rising_edges == 9U);
}

int main(void)
{
    MockBus mock;
    SoftI2c_Bus bus;
    SoftI2c_Port invalid_port;
    SoftI2c_Config invalid_config;

    TestAddressAckNackAndByteOrder();
    TestReadAckAndStop();
    TestTimerTimeoutAndWraparound();
    TestBusBusyAndRecoveryBounds();

    CHECK(Mock_InitBus(&mock, &bus) == SOFT_I2C_OK);
    memset(&invalid_port, 0, sizeof(invalid_port));
    invalid_config = SoftI2c_DefaultConfig(1U);
    CHECK(SoftI2c_Init(&bus, &invalid_port, &invalid_config) ==
          SOFT_I2C_INVALID_ARGUMENT);
    CHECK(SoftI2c_Init(NULL, &invalid_port, &invalid_config) ==
          SOFT_I2C_INVALID_ARGUMENT);
    CHECK(SoftI2c_ProbeAddress(&bus, 0x80U) == SOFT_I2C_INVALID_ARGUMENT);

    if (failures == 0U) {
        (void)printf("soft_i2c: %u checks passed\n", checks);
        return 0;
    }

    (void)printf("soft_i2c: %u/%u checks failed\n", failures, checks);
    return 1;
}
