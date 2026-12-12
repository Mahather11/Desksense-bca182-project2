#include "ap3216c.h"

#include <stdio.h>
#include <string.h>

static unsigned checks, failures;
#define CHECK(expr) do { ++checks; if (!(expr)) { ++failures; \
    fprintf(stderr, "line %d: %s\n", __LINE__, #expr); } } while (0)

typedef struct {
    char op;
    uint8_t reg;
    uint8_t value;
    HwI2c2Result result;
} Exchange;

static const Exchange *script;
static size_t script_len, used;
static unsigned waits, last_wait;

#define R(reg, value) {'r', reg, value, HW_I2C2_OK}
#define W(reg, value) {'w', reg, value, HW_I2C2_OK}
#define F(op, reg, error) {op, reg, 0U, error}
#define SCRIPT(rows) install(rows, sizeof rows / sizeof rows[0])
#define SETTINGS(mode, range, cal) \
    R(0x00U, mode), R(0x10U, range), R(0x19U, cal), \
    R(0x20U, 0x05U), R(0x23U, 0U), R(0x24U, 0U)

static void install(const Exchange *rows, size_t size)
{
    script = rows;
    script_len = size;
    used = 0U;
    waits = 0U;
    last_wait = 0U;
}

static const Exchange *next(char op, uint8_t address, uint8_t reg, uint16_t len)
{
    CHECK(address == 0x1EU && len == 1U);
    CHECK(used < script_len);
    if (used >= script_len) {
        return NULL;
    }
    const Exchange *item = &script[used++];
    CHECK(item->reg == reg && item->op == op);
    return item;
}

static HwI2c2Result mock_read(uint8_t address, uint8_t reg, uint8_t *data, uint16_t len)
{
    const Exchange *item = next('r', address, reg, len);
    if (item == NULL) {
        return HW_I2C2_TRANSFER_ERROR;
    }
    *data = item->value;   /* Deliberately touches data even on failure. */
    return item->result;
}

static HwI2c2Result mock_write(uint8_t address, uint8_t reg, const uint8_t *data,
                                uint16_t len)
{
    const Exchange *item = next('w', address, reg, len);
    if (item == NULL) {
        return HW_I2C2_TRANSFER_ERROR;
    }
    if (item->result == HW_I2C2_OK) {
        CHECK(*data == item->value);
    }
    return item->result;
}

static void mock_delay(uint32_t ms)
{
    ++waits;
    last_wait = ms;
}

static const Ap3216cPort port = {mock_read, mock_write, mock_delay};

static void test_init(Ap3216c *dev)
{
    static const Exchange cold[] = {
        SETTINGS(0x00U, 0x00U, 0x40U), W(0x00U, 3U), R(0x00U, 0xE3U)
    };
    static const Exchange old_mode[] = {
        SETTINGS(0xE1U, 0xC7U, 0x50U), W(0x00U, 0U), R(0x00U, 0xE0U),
        W(0x00U, 3U), R(0x00U, 3U)
    };
    static const Exchange wrong_mode[] = {
        SETTINGS(0U, 0U, 0x40U), W(0x00U, 3U), R(0x00U, 1U)
    };
    static const Exchange write_timeout[] = {
        SETTINGS(0U, 0U, 0x40U), F('w', 0x00U, HW_I2C2_TIMEOUT)
    };
    static const Exchange bad_timing[] = {
        R(0x00U, 0U), R(0x10U, 0U), R(0x19U, 0x40U),
        R(0x20U, 0x05U), R(0x23U, 0U), R(0x24U, 0x20U)
    };
    static const Exchange no_device[] = {F('r', 0x00U, HW_I2C2_NACK)};
    static const Exchange warm[] = {SETTINGS(0x03U, 0x20U, 0x40U)};

    CHECK(Ap3216c_Init(NULL, &port) == AP3216C_INVALID_ARGUMENT);
    CHECK(Ap3216c_Init(dev, NULL) == AP3216C_INVALID_ARGUMENT && !dev->ready);
    Ap3216cPort incomplete = port;
    incomplete.delay_ms = NULL;
    CHECK(Ap3216c_Init(dev, &incomplete) == AP3216C_INVALID_ARGUMENT);

    SCRIPT(cold);
    CHECK(Ap3216c_Init(dev, &port) == AP3216C_OK && used == script_len);
    CHECK(dev->ready && dev->mode == 3U && dev->als_range == 0U);
    CHECK(dev->als_calibration == 0x40U && dev->ps_config == 0x05U);
    CHECK(waits == 1U && last_wait == AP3216C_FIRST_CONVERSION_MS);
    SCRIPT(old_mode);
    CHECK(Ap3216c_Init(dev, &port) == AP3216C_OK && used == script_len);
    CHECK(dev->ready && dev->mode == 3U && dev->als_range == 0U);
    CHECK(dev->als_calibration == 0x50U);
    SCRIPT(wrong_mode);
    CHECK(Ap3216c_Init(dev, &port) == AP3216C_INVALID_CONFIGURATION);
    CHECK(!dev->ready && used == script_len && waits == 0U);
    SCRIPT(write_timeout);
    CHECK(Ap3216c_Init(dev, &port) == AP3216C_COMMUNICATION_FAILURE);
    CHECK(!dev->ready && used == script_len && dev->last_bus_result == HW_I2C2_TIMEOUT);
    SCRIPT(bad_timing);
    CHECK(Ap3216c_Init(dev, &port) == AP3216C_INVALID_CONFIGURATION);
    CHECK(!dev->ready && used == script_len && dev->ps_wait == 0x20U);
    SCRIPT(no_device);
    CHECK(Ap3216c_Init(dev, &port) == AP3216C_COMMUNICATION_FAILURE);
    CHECK(!dev->ready && used == 1U && dev->last_bus_result == HW_I2C2_NACK);
    SCRIPT(warm);
    CHECK(Ap3216c_Init(dev, &port) == AP3216C_OK && used == script_len);
    CHECK(dev->als_range == 2U && waits == 1U);
}

static void test_lux(void)
{
    /* Rev 0.86, p. 18. These scalars apply only to the chosen estimate. */
    const uint32_t expected[] = {3500000U, 788000U, 197000U, 49000U};
    uint32_t lux = 1U;
    for (uint8_t range = 0U; range < 4U; ++range) {
        CHECK(Ap3216c_EstimateLux(range, 0x40U, 1000U, &lux));
        CHECK(lux == expected[range]);
    }
    CHECK(Ap3216c_EstimateLux(0U, 0x40U, 0U, &lux) && lux == 0U);
    CHECK(Ap3216c_EstimateLux(0U, 0x40U, UINT16_MAX - 1U, &lux) && lux == 229369000U);
    CHECK(!Ap3216c_EstimateLux(1U, 0x40U, UINT16_MAX, &lux) && lux == 0U);
    CHECK(!Ap3216c_EstimateLux(2U, 0x50U, 100U, &lux));
    CHECK(!Ap3216c_EstimateLux(4U, 0x40U, 100U, &lux));
    CHECK(!Ap3216c_EstimateLux(0U, 0x40U, 1U, NULL));
}

static void test_samples(Ap3216c *dev)
{
    static const Exchange nominal[] = {
        R(0x00U, 0xE3U), R(0x0CU, 0x34U), R(0x0DU, 0x12U),
        R(0x0EU, 0xB5U), R(0x0FU, 0x92U), R(0x0AU, 0x7DU), R(0x0BU, 0x55U)
    };
    static const Exchange max[] = {
        R(0x00U, 3U), R(0x0CU, 0xFFU), R(0x0DU, 0xFFU),
        R(0x0EU, 0x3FU), R(0x0FU, 0x3FU), R(0x0AU, 0x7FU), R(0x0BU, 0xFFU)
    };
    static const Exchange zero[] = {
        R(0x00U, 3U), R(0x0CU, 0U), R(0x0DU, 0U),
        R(0x0EU, 0x30U), R(0x0FU, 0U), R(0x0AU, 0x7CU), R(0x0BU, 0U)
    };
    static const Exchange ir_only_overflow[] = {
        R(0x00U, 3U), R(0x0CU, 1U), R(0x0DU, 0U),
        R(0x0EU, 0U), R(0x0FU, 0U), R(0x0AU, 0x80U), R(0x0BU, 0xFFU)
    };
    static const Exchange ps_only_overflow[] = {
        R(0x00U, 3U), R(0x0CU, 1U), R(0x0DU, 0U),
        R(0x0EU, 0x80U), R(0x0FU, 0xC0U), R(0x0AU, 0U), R(0x0BU, 0U)
    };
    static const Exchange invalid_ps[] = {
        R(0x00U, 3U), R(0x0CU, 1U), R(0x0DU, 0U),
        R(0x0EU, 0U), R(0x0FU, 0x80U), R(0x0AU, 0U), R(0x0BU, 0U)
    };
    static const Exchange retry[] = {
        R(0x00U, 3U), R(0x0CU, 0xAAU), F('r', 0x0DU, HW_I2C2_TIMEOUT),
        R(0x0CU, 0x35U), R(0x0DU, 0x12U),
        F('r', 0x0EU, HW_I2C2_BUSY), F('r', 0x0EU, HW_I2C2_BUSY),
        R(0x0AU, 3U), R(0x0BU, 0U)
    };
    static const Exchange failed_mode_read[] = {F('r', 0x00U, HW_I2C2_TIMEOUT)};
    static const Exchange unexpected_mode[] = {R(0x00U, 0U)};
    Ap3216cSample s;
    CHECK(Ap3216c_Read(dev, NULL) == AP3216C_INVALID_ARGUMENT);
    CHECK(Ap3216c_Read(NULL, &s) == AP3216C_INVALID_ARGUMENT);
    CHECK(s.als.result == AP3216C_INVALID_ARGUMENT && s.ps.result == s.ir.result);

    SCRIPT(nominal);
    CHECK(Ap3216c_Read(dev, &s) == AP3216C_OK && used == script_len);
    CHECK(s.als.raw == 0x1234U && s.ps.raw == 0x125U && s.ir.raw == 0x155U);
    CHECK(s.lux_available && s.lux_x10000 == 0x1234U * 197U);
    CHECK(s.object_detected && !s.ps_overflow && !s.ir_overflow);

    SCRIPT(max);
    CHECK(Ap3216c_Read(dev, &s) == AP3216C_OK && used == script_len);
    CHECK(s.als.raw == UINT16_MAX && s.ps.raw == 1023U && s.ir.raw == 1023U);
    CHECK(s.als_full_scale && !s.lux_available && !s.object_detected);

    SCRIPT(zero);
    CHECK(Ap3216c_Read(dev, &s) == AP3216C_OK && used == script_len);
    CHECK(s.als.raw == 0U && s.ps.raw == 0U && s.ir.raw == 0U);
    CHECK(s.als.result == AP3216C_OK && s.ps.result == AP3216C_OK && s.ir.result == AP3216C_OK);
    CHECK(s.lux_available && s.lux_x10000 == 0U && !s.als_full_scale);

    SCRIPT(ir_only_overflow);
    CHECK(Ap3216c_Read(dev, &s) == AP3216C_IR_OVERFLOW && used == script_len);
    CHECK(s.ir_overflow && s.ir.result == AP3216C_IR_OVERFLOW && s.ps.result == AP3216C_OK);
    CHECK(s.als.result == AP3216C_OK && s.lux_available);

    SCRIPT(ps_only_overflow);
    CHECK(Ap3216c_Read(dev, &s) == AP3216C_IR_OVERFLOW && used == script_len);
    CHECK(s.ps_overflow && s.ps.result == AP3216C_IR_OVERFLOW && !s.object_detected);
    CHECK(s.ir.result == AP3216C_OK && s.als.result == AP3216C_OK);

    SCRIPT(invalid_ps);
    CHECK(Ap3216c_Read(dev, &s) == AP3216C_INVALID_RESPONSE && used == script_len);
    CHECK(s.ps.result == AP3216C_INVALID_RESPONSE && !s.object_detected);

    SCRIPT(retry);
    CHECK(Ap3216c_Read(dev, &s) == AP3216C_COMMUNICATION_FAILURE && used == script_len);
    CHECK(s.als.raw == 0x1235U && s.als.result == AP3216C_OK && s.ir.raw == 3U);
    CHECK(s.ps.result == AP3216C_COMMUNICATION_FAILURE && s.ps.bus_result == HW_I2C2_BUSY);
    CHECK(waits == 2U && last_wait == 5U);

    SCRIPT(failed_mode_read);
    CHECK(Ap3216c_Read(dev, &s) == AP3216C_COMMUNICATION_FAILURE && used == script_len);
    CHECK(s.als.bus_result == HW_I2C2_TIMEOUT && s.ps.bus_result == HW_I2C2_TIMEOUT &&
          s.ir.bus_result == HW_I2C2_TIMEOUT);
    CHECK(!s.lux_available && s.als.raw == 0U && s.ir.raw == 0U);

    SCRIPT(unexpected_mode);
    CHECK(Ap3216c_Read(dev, &s) == AP3216C_INVALID_CONFIGURATION && used == script_len);
    CHECK(!dev->ready && s.als.result == AP3216C_INVALID_CONFIGURATION);
    CHECK(Ap3216c_Read(dev, &s) == AP3216C_NOT_INITIALIZED && used == script_len);
}

int main(void)
{
    Ap3216c dev = {0};
    test_init(&dev);
    test_lux();
    test_samples(&dev);
    if (failures != 0U) {
        fprintf(stderr, "ap3216c: %u of %u checks failed\n", failures, checks);
        return 1;
    }
    printf("ap3216c: %u checks passed\n", checks);
    return 0;
}
