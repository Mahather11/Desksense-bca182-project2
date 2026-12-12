#include "icm20608.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { READ, WRITE, DELAY } Op;
typedef struct {
    Op op;
    uint8_t reg;
    uint16_t size;
    HwI2c2Result result;
    uint8_t bytes[ICM20608_FRAME_BYTES];
} Request;

static Request script[80];
static size_t used, cursor;
static unsigned checks, writes;

#define CHECK(expr) do { \
    ++checks; \
    if (!(expr)) { \
        fprintf(stderr, "Line %d: %s (operation %zu/%zu)\n", \
                __LINE__, #expr, cursor, used); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

#define NEAR(actual, expected) CHECK(fabsf((actual) - (expected)) < 0.0001f)

static void begin(void)
{
    used = 0U;
    cursor = 0U;
    writes = 0U;
}

static void append(Request request)
{
    CHECK(used < sizeof script / sizeof script[0]);
    script[used++] = request;
}

static void reg_read(uint8_t reg, uint8_t value)
{
    append((Request){READ, reg, 1U, HW_I2C2_OK, {value}});
}

static void reg_write(uint8_t reg, uint8_t value)
{
    append((Request){WRITE, reg, 1U, HW_I2C2_OK, {value}});
}

static void delay(uint16_t ms)
{
    append((Request){DELAY, 0U, ms, HW_I2C2_OK, {0}});
}

static const Request *take(Op op, uint8_t reg, uint16_t size)
{
    CHECK(cursor < used);
    const Request *r = &script[cursor++];
    CHECK(r->op == op);
    CHECK(r->reg == reg);
    CHECK(r->size == size);
    return r;
}

static HwI2c2Result mock_read(uint8_t addr, uint8_t reg, uint8_t *data, uint16_t size)
{
    CHECK(addr == 0x68U);
    const Request *r = take(READ, reg, size);
    /* Simulate HAL touching some bytes before reporting a failed transfer. */
    memcpy(data, r->bytes, r->result == HW_I2C2_OK ? size : 1U);
    return r->result;
}

static HwI2c2Result mock_write(uint8_t addr, uint8_t reg, const uint8_t *data, uint16_t size)
{
    CHECK(addr == 0x68U);
    const Request *r = take(WRITE, reg, size);
    CHECK(memcmp(data, r->bytes, size) == 0);
    ++writes;
    return r->result;
}

static void mock_delay(uint32_t ms)
{
    CHECK(ms <= UINT16_MAX);
    (void)take(DELAY, 0U, (uint16_t)ms);
}

static const Icm20608Port port = {mock_read, mock_write, mock_delay};

static void verified_identity(uint8_t retained_int_enable)
{
    reg_read(0x75U, 0xAFU);
    reg_read(0x6BU, 0x40U);
    reg_read(0x1EU, 0U);
    reg_read(0x23U, 0U);
    reg_read(0x37U, 0U);
    reg_read(0x38U, retained_int_enable);
    reg_read(0x6AU, 0U);
}

static Icm20608 initialized(uint8_t retained_int_enable)
{
    Icm20608 dev = {0};
    begin();
    verified_identity(retained_int_enable);
    reg_write(0x6BU, 0x01U);
    delay(6U);
    reg_read(0x6BU, 0x01U);
    reg_write(0x6CU, 0x00U);
    reg_read(0x6CU, 0x00U);
    reg_write(0x19U, 9U);
    reg_read(0x19U, 9U);
    reg_write(0x1AU, 6U);
    reg_read(0x1AU, 6U);
    reg_write(0x1BU, 0U);
    reg_read(0x1BU, 4U); /* Reserved bit does not invalidate the range readback. */
    reg_write(0x1CU, 0U);
    reg_read(0x1CU, 0U);
    reg_write(0x1DU, 6U);
    reg_read(0x1DU, 6U);
    reg_write(0x38U, 0x01U);
    reg_read(0x38U, 0x01U);
    delay(100U);
    CHECK(Icm20608_Init(&dev, &port) == ICM20608_OK);
    CHECK(dev.ready && dev.id_read && dev.who_am_i == 0xAFU);
    CHECK(cursor == used && writes == 8U);
    return dev;
}

static void initialization_failures(void)
{
    Icm20608 dev = {0};
    Icm20608Sample sample = {.raw_available = true};

    begin();
    reg_read(0x75U, 0x70U);
    CHECK(Icm20608_Init(&dev, &port) == ICM20608_ID_MISMATCH);
    CHECK(dev.id_read && dev.who_am_i == 0x70U && !dev.ready);
    CHECK(cursor == used && writes == 0U);
    CHECK(Icm20608_Read(&dev, &sample) == ICM20608_NOT_INITIALIZED);
    CHECK(!sample.raw_available);

    begin();
    append((Request){READ, 0x75U, 1U, HW_I2C2_TIMEOUT, {0xAFU}});
    CHECK(Icm20608_Init(&dev, &port) == ICM20608_TIMEOUT);
    CHECK(!dev.id_read && !dev.ready);
    CHECK(cursor == used && writes == 0U);

    begin();
    reg_read(0x75U, 0xAFU);
    reg_read(0x6BU, 0x80U);
    CHECK(Icm20608_Init(&dev, &port) == ICM20608_INIT_FAILED);
    CHECK(dev.id_read && !dev.ready && writes == 0U && cursor == used);

    begin();
    reg_read(0x75U, 0xAFU);
    reg_read(0x6BU, 0x40U);
    reg_read(0x1EU, 0U);
    reg_read(0x23U, 0U);
    reg_read(0x37U, 0x10U);
    CHECK(Icm20608_Init(&dev, &port) == ICM20608_CONFIG_MISMATCH);
    CHECK(dev.last_reg == 0x37U && dev.readback == 0x10U && dev.compare_mask == 0x14U);
    CHECK(!dev.ready && writes == 0U && cursor == used);

    begin();
    verified_identity(0U);
    reg_write(0x6BU, 0x01U);
    delay(6U);
    reg_read(0x6BU, 0x40U);
    CHECK(Icm20608_Init(&dev, &port) == ICM20608_CONFIG_MISMATCH);
    CHECK(dev.last_reg == 0x6BU && dev.readback == 0x40U && dev.expected == 0x01U);
    CHECK(!dev.ready && writes == 1U && cursor == used);
}

static const uint8_t words[] = {
    0x40U, 0x00U, 0xE0U, 0x00U, 0x00U, 0x00U, 0x01U, 0x47U,
    0x05U, 0x1EU, 0xFDU, 0x71U, 0x00U, 0x00U
};

static void decode(void)
{
    Icm20608Sample s;
    CHECK(Icm20608_Decode(words, sizeof words, &s) == ICM20608_OK);
    CHECK(s.raw_available);
    CHECK(s.accel_raw[0] == 16384 && s.accel_raw[1] == -8192 && s.accel_raw[2] == 0);
    CHECK(s.gyro_raw[0] == 1310 && s.gyro_raw[1] == -655 && s.gyro_raw[2] == 0);
    CHECK(s.temp_raw == 327);
    NEAR(s.accel_g[0], 1.0f);
    NEAR(s.accel_g[1], -0.5f);
    NEAR(s.accel_g[2], 0.0f);
    NEAR(s.gyro_dps[0], 10.0f);
    NEAR(s.gyro_dps[1], -5.0f);
    NEAR(s.gyro_dps[2], 0.0f);
    NEAR(s.die_temp_c, 26.000612f);
    NEAR(s.accel_mag_g, 1.118034f);
    NEAR(s.gyro_mag_dps, 11.180340f);

    uint8_t frame[14] = {0};
    CHECK(Icm20608_Decode(frame, sizeof frame, &s) == ICM20608_OK);
    CHECK(s.raw_available && s.accel_raw[0] == 0 && s.gyro_raw[0] == 0);
    NEAR(s.die_temp_c, 25.0f);
    NEAR(s.accel_mag_g, 0.0f);
    NEAR(s.gyro_mag_dps, 0.0f);
    frame[0] = 0x80U;
    frame[8] = 0x7FU;
    frame[9] = 0xFFU;
    CHECK(Icm20608_Decode(frame, sizeof frame, &s) == ICM20608_CLIPPED);
    CHECK(s.raw_available && s.accel_raw[0] == INT16_MIN && s.gyro_raw[0] == INT16_MAX);
    frame[0] = 0x00U;
    CHECK(Icm20608_Decode(frame, sizeof frame, &s) == ICM20608_CLIPPED);
    frame[9] = 0xFEU;
    frame[6] = 0xFEU;
    frame[7] = 0xB9U;
    CHECK(Icm20608_Decode(frame, sizeof frame, &s) == ICM20608_OK);
    CHECK(s.temp_raw == -327 && s.gyro_raw[0] == 32766);
    NEAR(s.die_temp_c, 23.999388f);
}

static void settings(uint8_t gyro)
{
    append((Request){READ, 0x19U, 5U, HW_I2C2_OK, {9U, 6U, gyro, 0U, 6U}});
}

static void fresh(void)
{
    reg_read(0x3AU, 0x01U); /* Discard a sample already pending. */
    delay(2U);
    reg_read(0x3AU, 0x01U);
}

static void burst(HwI2c2Result result)
{
    Request r = {READ, 0x3BU, 14U, result, {0}};
    memcpy(r.bytes, words, sizeof words);
    append(r);
}

static void acquisition(void)
{
    Icm20608 dev = initialized(0U);
    Icm20608Sample sample;

    begin();
    settings(0U);
    reg_read(0x3AU, 0x01U);
    delay(2U);
    reg_read(0x3AU, 0x00U);
    delay(2U);
    reg_read(0x3AU, 0x01U);
    burst(HW_I2C2_OK);
    reg_read(0x3AU, 0x00U);
    CHECK(Icm20608_Read(&dev, &sample) == ICM20608_OK);
    CHECK(sample.raw_available && sample.accel_raw[1] == -8192);
    CHECK(cursor == used && writes == 0U);

    begin();
    settings(0U);
    reg_read(0x3AU, 0x01U);
    for (unsigned i = 0; i < 8; ++i) {
        delay(2U);
        reg_read(0x3AU, 0x00U);
    }
    CHECK(Icm20608_Read(&dev, &sample) == ICM20608_DATA_NOT_READY);
    CHECK(!sample.raw_available && cursor == used);

    begin();
    settings(0U);
    fresh();
    burst(HW_I2C2_NACK);
    delay(2U);
    fresh();
    burst(HW_I2C2_OK);
    reg_read(0x3AU, 0x00U);
    CHECK(Icm20608_Read(&dev, &sample) == ICM20608_OK);
    CHECK(sample.raw_available && cursor == used && dev.bus_result == HW_I2C2_OK);

    begin();
    settings(0U);
    fresh();
    burst(HW_I2C2_OK);
    reg_read(0x3AU, 0x01U);
    delay(2U);
    fresh();
    burst(HW_I2C2_OK);
    reg_read(0x3AU, 0x01U);
    CHECK(Icm20608_Read(&dev, &sample) == ICM20608_FRAME_OVERRUN);
    CHECK(!sample.raw_available && cursor == used);

    begin();
    settings(0U);
    fresh();
    burst(HW_I2C2_BUSY);
    delay(2U);
    fresh();
    burst(HW_I2C2_TIMEOUT);
    CHECK(Icm20608_Read(&dev, &sample) == ICM20608_TIMEOUT);
    CHECK(!sample.raw_available && dev.bus_result == HW_I2C2_TIMEOUT && cursor == used);

    begin();
    settings(0U);
    fresh();
    burst(HW_I2C2_BUS_ERROR);
    CHECK(Icm20608_Read(&dev, &sample) == ICM20608_COMMUNICATION_FAILURE);
    CHECK(!sample.raw_available && dev.bus_result == HW_I2C2_BUS_ERROR && cursor == used);

    begin();
    settings(0x08U);
    CHECK(Icm20608_Read(&dev, &sample) == ICM20608_CONFIG_MISMATCH);
    CHECK(!sample.raw_available && !dev.ready && dev.last_reg == 0x1BU && cursor == used);
    CHECK(Icm20608_Read(&dev, &sample) == ICM20608_NOT_INITIALIZED);
}

static void motion(void)
{
    Icm20608Motion state = {0};
    const Icm20608MotionConfig *cfg = &Icm20608_DefaultMotion;
    const float vector[3] = {-3.0f, 0.0f, 4.0f};
    NEAR(Icm20608_Magnitude(vector), 5.0f);
    CHECK(isnan(Icm20608_Magnitude(NULL)));
    CHECK(!Icm20608_UpdateMotion(&state, cfg, 1.0f, 0.0f));
    CHECK(!Icm20608_UpdateMotion(&state, cfg, 1.0f, 15.0f));
    CHECK(!Icm20608_UpdateMotion(&state, cfg, 1.0f, 14.0f));
    CHECK(!Icm20608_UpdateMotion(&state, cfg, 1.20f, 0.0f));
    CHECK(Icm20608_UpdateMotion(&state, cfg, 1.0f, 16.0f));
    CHECK(Icm20608_UpdateMotion(&state, cfg, 1.0f, 8.0f));
    CHECK(Icm20608_UpdateMotion(&state, cfg, 1.10f, 0.0f));
    CHECK(Icm20608_UpdateMotion(&state, cfg, 1.0f, 8.0f));
    CHECK(Icm20608_UpdateMotion(&state, cfg, 1.0f, 8.0f));
    CHECK(!Icm20608_UpdateMotion(&state, cfg, 1.0f, 8.0f));
    CHECK(!Icm20608_UpdateMotion(&state, cfg, 0.83f, 1.0f));
    CHECK(Icm20608_UpdateMotion(&state, cfg, 0.83f, 1.0f));
    CHECK(!Icm20608_UpdateMotion(&state, cfg, NAN, 1.0f));
    CHECK(!state.active && state.consecutive == 0U);
}

static void invalid_arguments(void)
{
    Icm20608 dev = {0};
    const Icm20608Port no_delay = {mock_read, mock_write, NULL};
    Icm20608Sample s = {.raw_available = true};
    CHECK(Icm20608_Init(NULL, &port) == ICM20608_INVALID_ARGUMENT);
    CHECK(Icm20608_Init(&dev, NULL) == ICM20608_INVALID_ARGUMENT);
    CHECK(Icm20608_Init(&dev, &no_delay) == ICM20608_INVALID_ARGUMENT);
    CHECK(Icm20608_Read(&dev, NULL) == ICM20608_INVALID_ARGUMENT);
    CHECK(Icm20608_Read(NULL, &s) == ICM20608_INVALID_ARGUMENT && !s.raw_available);
    CHECK(Icm20608_Decode(words, sizeof words, NULL) == ICM20608_INVALID_ARGUMENT);
    CHECK(Icm20608_Decode(words, sizeof words - 1U, &s) == ICM20608_INVALID_ARGUMENT);
    CHECK(Icm20608_Decode(NULL, sizeof words, &s) == ICM20608_INVALID_ARGUMENT);
    CHECK(!s.raw_available);
    CHECK(!Icm20608_UpdateMotion(NULL, &Icm20608_DefaultMotion, 1.0f, 0.0f));
    CHECK(strcmp(Icm20608_ResultName(ICM20608_FRAME_OVERRUN), "FRAME_OVERRUN") == 0);
}

int main(void)
{
    initialization_failures();
    decode();
    acquisition();
    (void)initialized(0x01U);
    motion();
    invalid_arguments();
    printf("ICM20608: %u checks passed\n", checks);
    return EXIT_SUCCESS;
}
