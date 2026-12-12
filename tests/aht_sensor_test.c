#include "aht_sensor.h"

#include <stdio.h>
#include <string.h>

#define FAKE_CAPACITY 64U

static unsigned int checks;
static unsigned int failures;

#define CHECK(condition, name)                                               \
    do {                                                                     \
        ++checks;                                                            \
        if (!(condition)) {                                                  \
            ++failures;                                                     \
            (void)fprintf(stderr, "FAIL: %s\n", (name));                  \
        }                                                                    \
    } while (0)

typedef struct {
    SoftI2c_Result start_result;
    SoftI2c_Result stop_result;
    SoftI2c_Result fail_write_result;
    SoftI2c_Result fail_read_result;
    SoftI2c_Result fail_start_result;
    int fail_write_value;
    unsigned int fail_start_call;
    unsigned int fail_read_call;
    unsigned int starts;
    unsigned int stops;
    unsigned int writes;
    unsigned int reads;
    unsigned int delay_calls;
    uint32_t delay_total_ms;
    bool transaction_active;
    bool delay_inside_transaction;
    uint8_t tx[FAKE_CAPACITY];
    bool ack[FAKE_CAPACITY];
    uint8_t rx[FAKE_CAPACITY];
    unsigned int rx_count;
    unsigned int rx_index;
} FakePort;

static void Fake_Init(FakePort *fake)
{
    memset(fake, 0, sizeof(*fake));
    fake->start_result = SOFT_I2C_OK;
    fake->stop_result = SOFT_I2C_OK;
    fake->fail_write_result = SOFT_I2C_DATA_NACK;
    fake->fail_read_result = SOFT_I2C_TIMEOUT;
    fake->fail_start_result = SOFT_I2C_TIMEOUT;
    fake->fail_write_value = -1;
}

static SoftI2c_Result Fake_Start(void *context)
{
    FakePort *fake = (FakePort *)context;
    ++fake->starts;
    if ((fake->fail_start_call != 0U) &&
        (fake->starts == fake->fail_start_call)) {
        return fake->fail_start_result;
    }
    if (fake->start_result != SOFT_I2C_OK) {
        return fake->start_result;
    }
    fake->transaction_active = true;
    return SOFT_I2C_OK;
}

static SoftI2c_Result Fake_WriteByte(void *context, uint8_t value)
{
    FakePort *fake = (FakePort *)context;
    unsigned int index = fake->writes++;
    if (index < FAKE_CAPACITY) {
        fake->tx[index] = value;
    }
    if ((fake->fail_write_value >= 0) &&
        (value == (uint8_t)fake->fail_write_value)) {
        return fake->fail_write_result;
    }
    return SOFT_I2C_OK;
}

static SoftI2c_Result Fake_ReadByte(void *context, bool acknowledge,
                                    uint8_t *value)
{
    FakePort *fake = (FakePort *)context;
    unsigned int index = fake->reads++;
    if (index < FAKE_CAPACITY) {
        fake->ack[index] = acknowledge;
    }
    if ((fake->fail_read_call != 0U) &&
        (fake->reads == fake->fail_read_call)) {
        return fake->fail_read_result;
    }
    if ((value == NULL) || (fake->rx_index >= fake->rx_count)) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }
    *value = fake->rx[fake->rx_index++];
    return SOFT_I2C_OK;
}

static SoftI2c_Result Fake_Stop(void *context)
{
    FakePort *fake = (FakePort *)context;
    ++fake->stops;
    fake->transaction_active = false;
    return fake->stop_result;
}

static void Fake_Delay(void *context, uint32_t milliseconds)
{
    FakePort *fake = (FakePort *)context;
    ++fake->delay_calls;
    fake->delay_total_ms += milliseconds;
    if (fake->transaction_active) {
        fake->delay_inside_transaction = true;
    }
}

static AhtSensor_Result Fake_Bind(FakePort *fake, AhtSensor *sensor,
                                  uint8_t address7)
{
    AhtSensor_Port port;
    port.context = fake;
    port.start = Fake_Start;
    port.write_byte = Fake_WriteByte;
    port.read_byte = Fake_ReadByte;
    port.stop = Fake_Stop;
    port.delay_ms = Fake_Delay;
    return AhtSensor_Bind(sensor, &port, address7);
}

static void Fake_Queue(FakePort *fake, const uint8_t *data, unsigned int count)
{
    unsigned int index;
    for (index = 0U; (index < count) && (index < FAKE_CAPACITY); ++index) {
        fake->rx[fake->rx_count++] = data[index];
    }
}

static void EncodeFrame(uint8_t status, uint32_t raw_humidity,
                        uint32_t raw_temperature, uint8_t frame[6])
{
    frame[0] = status;
    frame[1] = (uint8_t)(raw_humidity >> 12U);
    frame[2] = (uint8_t)(raw_humidity >> 4U);
    frame[3] = (uint8_t)(((raw_humidity & 0x0FU) << 4U) |
                         ((raw_temperature >> 16U) & 0x0FU));
    frame[4] = (uint8_t)(raw_temperature >> 8U);
    frame[5] = (uint8_t)raw_temperature;
}

static void TestBindAndArguments(void)
{
    FakePort fake;
    AhtSensor sensor;
    AhtSensor_Port invalid_port;
    uint8_t frame[6] = {0U};
    AhtSensor_Measurement measurement;

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, AHT_SENSOR_ADDRESS7_DEFAULT) ==
          AHT_SENSOR_OK, "binds the documented seven-bit address");
    CHECK(sensor.address7 == 0x38U, "stores address as seven bits");
    CHECK(AhtSensor_Bind(NULL, NULL, 0x38U) == AHT_SENSOR_INVALID_ARGUMENT,
          "rejects null sensor arguments");
    memset(&invalid_port, 0, sizeof(invalid_port));
    CHECK(AhtSensor_Bind(&sensor, &invalid_port, 0x38U) ==
          AHT_SENSOR_INVALID_ARGUMENT, "rejects incomplete port callbacks");
    CHECK(AhtSensor_Bind(&sensor, &invalid_port, 0x80U) ==
          AHT_SENSOR_INVALID_ARGUMENT, "rejects address outside seven-bit range");
    CHECK(AhtSensor_Decode(NULL, sizeof(frame), &measurement) == AHT_SENSOR_INVALID_ARGUMENT,
          "decoder rejects a null frame");
    CHECK(AhtSensor_Decode(frame, sizeof(frame), NULL) == AHT_SENSOR_INVALID_ARGUMENT,
          "decoder rejects a null result");
    CHECK(AhtSensor_Decode(frame, sizeof(frame) - 1U, &measurement) ==
          AHT_SENSOR_INVALID_RESPONSE,
          "decoder rejects a truncated six-byte response frame");
    CHECK(AhtSensor_Read(NULL, &measurement) == AHT_SENSOR_INVALID_ARGUMENT,
          "read rejects a null sensor");
}

static void TestReadyMeasurementAndAddressing(void)
{
    FakePort fake;
    AhtSensor sensor;
    AhtSensor_Measurement sample;
    const uint8_t ready = 0x18U;
    uint8_t frame[6];
    unsigned int tx_before;
    AhtSensor_Result result;

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, 0x38U) == AHT_SENSOR_OK,
          "binds sensor for nominal sample");
    Fake_Queue(&fake, &ready, 1U);
    CHECK(AhtSensor_Initialize(&sensor) == AHT_SENSOR_OK,
          "accepts documented ready/calibrated status");
    CHECK(sensor.initialized, "marks a ready sensor initialized");
    CHECK(fake.delay_total_ms == 100U,
          "waits the AHT21 minimum power-up interval");
    CHECK(fake.tx[0] == 0x71U,
          "sends read address byte once from seven-bit 0x38");
    CHECK(!fake.ack[0], "NACKs the final byte of a status-only read");

    EncodeFrame(0x18U, 629146U, 0x60000U, frame);
    Fake_Queue(&fake, frame, sizeof(frame));
    tx_before = fake.writes;
    result = AhtSensor_Read(&sensor, &sample);
    CHECK(result == AHT_SENSOR_OK, "decodes a valid temperature/humidity frame");
    CHECK(sample.valid, "marks only a valid measurement as valid");
    CHECK(sample.status == 0x18U, "retains the actual status byte");
    CHECK(sample.raw_humidity == 629146U,
          "decodes the twenty-bit humidity sample");
    CHECK(sample.raw_temperature == 0x60000U,
          "decodes the twenty-bit temperature sample");
    CHECK(sample.temperature_celsius > 24.99f &&
          sample.temperature_celsius < 25.01f,
          "converts the temperature sample to about 25 C");
    CHECK(sample.humidity_percent > 59.99f &&
          sample.humidity_percent < 60.01f,
          "converts the humidity sample to about 60 percent");
    CHECK(fake.tx[tx_before] == 0x70U &&
          fake.tx[tx_before + 1U] == 0xACU &&
          fake.tx[tx_before + 2U] == 0x33U &&
          fake.tx[tx_before + 3U] == 0x00U,
          "sends exactly the documented measurement command");
    CHECK(fake.ack[1] && fake.ack[2] && fake.ack[3] && fake.ack[4] &&
          fake.ack[5] && !fake.ack[6],
          "ACKs status and intermediate data, NACKs final sixth response byte");
    CHECK(fake.delay_total_ms == 190U,
          "waits outside bus transactions for settle and conversion");
    CHECK(!fake.delay_inside_transaction,
          "never holds the software I2C transaction during conversion waits");
    CHECK(fake.stops == 3U,
          "closes status, command, and data transactions");
    CHECK(strcmp(AhtSensor_ResultName(AHT_SENSOR_OK), "NONE") == 0,
          "formats the success result consistently");
}

static void TestStatusHandling(void)
{
    FakePort fake;
    AhtSensor sensor;
    const uint8_t uncalibrated = 0x08U;
    const uint8_t busy = 0x98U;

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, 0x38U) == AHT_SENSOR_OK,
          "binds uncalibrated status fixture");
    Fake_Queue(&fake, &uncalibrated, 1U);
    CHECK(AhtSensor_Initialize(&sensor) ==
          AHT_SENSOR_INITIALIZATION_REQUIRED,
          "reports initialization-required status");
    CHECK(!sensor.initialized, "does not arm measurement when not ready");
    CHECK(fake.writes == 1U && fake.tx[0] == 0x71U,
          "does not issue an undocumented or model-specific init write");

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, 0x38U) == AHT_SENSOR_OK,
          "binds busy startup fixture");
    Fake_Queue(&fake, &busy, 1U);
    CHECK(AhtSensor_Initialize(&sensor) == AHT_SENSOR_INVALID_STATUS,
          "rejects busy status after the startup wait");
}

static void TestDecodeBoundariesAndRange(void)
{
    AhtSensor_Measurement sample;
    uint8_t frame[6];
    AhtSensor_Result result;

    EncodeFrame(0x18U, 0U, 52429U, frame);
    result = AhtSensor_Decode(frame, sizeof(frame), &sample);
    CHECK(result == AHT_SENSOR_OK && sample.valid,
          "accepts humidity zero and the quantized common minimum temperature");
    CHECK(sample.humidity_percent == 0.0f,
          "preserves zero relative humidity as a real valid value");
    CHECK(sample.temperature_celsius >= -40.0f,
          "keeps the common minimum temperature within range");

    EncodeFrame(0x18U, 0xFFFFFU, 707788U, frame);
    result = AhtSensor_Decode(frame, sizeof(frame), &sample);
    CHECK(result == AHT_SENSOR_OK && sample.valid,
          "accepts maximum encodable humidity and common maximum temperature");
    CHECK(sample.humidity_percent < 100.0f && sample.humidity_percent > 99.99f,
          "decodes maximum humidity without clamping");
    CHECK(sample.temperature_celsius <= 85.0f,
          "keeps the decoded common maximum temperature within range");

    EncodeFrame(0x18U, 0U, 0U, frame);
    sample.valid = true;
    CHECK(AhtSensor_Decode(frame, sizeof(frame), &sample) == AHT_SENSOR_OUT_OF_COMMON_RANGE,
          "rejects a validly encoded value outside the common device range");
    CHECK(!sample.valid,
          "invalid range result cannot remain marked as valid");

    EncodeFrame(0x98U, 0U, 262144U, frame);
    CHECK(AhtSensor_Decode(frame, sizeof(frame), &sample) == AHT_SENSOR_INVALID_STATUS,
          "rejects a busy status in a decoded frame");
    EncodeFrame(0x10U, 0U, 262144U, frame);
    CHECK(AhtSensor_Decode(frame, sizeof(frame), &sample) ==
          AHT_SENSOR_INITIALIZATION_REQUIRED,
          "rejects a frame without the candidate ready mask");
}

static void TestBusyPollingBounds(void)
{
    FakePort fake;
    AhtSensor sensor;
    AhtSensor_Measurement sample;
    const uint8_t ready = 0x18U;
    const uint8_t busy = 0x98U;
    uint8_t frame[6];
    unsigned int index;

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, 0x38U) == AHT_SENSOR_OK,
          "binds delayed-conversion fixture");
    Fake_Queue(&fake, &ready, 1U);
    CHECK(AhtSensor_Initialize(&sensor) == AHT_SENSOR_OK,
          "initializes delayed-conversion fixture");
    Fake_Queue(&fake, &busy, 1U);
    EncodeFrame(0x18U, 524288U, 262144U, frame);
    Fake_Queue(&fake, frame, sizeof(frame));
    CHECK(AhtSensor_Read(&sensor, &sample) == AHT_SENSOR_OK,
          "retries a busy response and accepts the next ready frame");
    CHECK(sample.valid, "busy retry returns a valid sample only after completion");
    CHECK(fake.delay_total_ms == 200U,
          "adds one bounded poll interval after the initial conversion wait");
    CHECK(fake.stops == 4U,
          "stops the command and both read attempts");
    CHECK(!fake.delay_inside_transaction,
          "all conversion and poll waits occur outside transactions");

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, 0x38U) == AHT_SENSOR_OK,
          "binds busy-timeout fixture");
    Fake_Queue(&fake, &ready, 1U);
    CHECK(AhtSensor_Initialize(&sensor) == AHT_SENSOR_OK,
          "initializes busy-timeout fixture");
    for (index = 0U; index < AHT_SENSOR_BUSY_POLL_LIMIT; ++index) {
        Fake_Queue(&fake, &busy, 1U);
    }
    sample.valid = true;
    CHECK(AhtSensor_Read(&sensor, &sample) == AHT_SENSOR_BUSY_TIMEOUT,
          "stops after the fixed busy-poll limit");
    CHECK(!sample.valid && !sensor.initialized,
          "busy timeout invalidates the reading and initialization state");
    CHECK(fake.rx_index == fake.rx_count,
          "consumes only the bounded scripted status responses");
}

static void TestTransportErrorsAndCleanup(void)
{
    FakePort fake;
    AhtSensor sensor;
    AhtSensor_Measurement sample;
    const uint8_t ready = 0x18U;

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, 0x38U) == AHT_SENSOR_OK,
          "binds address NACK fixture");
    fake.fail_write_value = 0x71;
    Fake_Queue(&fake, &ready, 1U);
    CHECK(AhtSensor_Initialize(&sensor) == AHT_SENSOR_ADDRESS_NACK,
          "distinguishes an address NACK");
    CHECK(fake.stops == 1U, "attempts STOP after address NACK");

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, 0x38U) == AHT_SENSOR_OK,
          "binds data NACK fixture");
    Fake_Queue(&fake, &ready, 1U);
    CHECK(AhtSensor_Initialize(&sensor) == AHT_SENSOR_OK,
          "initializes data NACK fixture");
    fake.fail_write_value = 0x33;
    CHECK(AhtSensor_Read(&sensor, &sample) == AHT_SENSOR_DATA_NACK,
          "distinguishes a command/data NACK");
    CHECK(!sample.valid && fake.stops == 2U,
          "cleans up a failed write and leaves sample invalid");

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, 0x38U) == AHT_SENSOR_OK,
          "binds communication failure fixture");
    fake.fail_read_call = 1U;
    Fake_Queue(&fake, &ready, 1U);
    CHECK(AhtSensor_Initialize(&sensor) ==
          AHT_SENSOR_COMMUNICATION_FAILURE,
          "maps a transaction timeout to communication failure");
    CHECK(fake.stops == 1U, "attempts STOP after failed status read");

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, 0x38U) == AHT_SENSOR_OK,
          "binds STOP failure fixture");
    fake.stop_result = SOFT_I2C_BUS_STUCK;
    Fake_Queue(&fake, &ready, 1U);
    CHECK(AhtSensor_Initialize(&sensor) ==
          AHT_SENSOR_COMMUNICATION_FAILURE,
          "reports transaction cleanup failure");

    Fake_Init(&fake);
    CHECK(Fake_Bind(&fake, &sensor, 0x38U) == AHT_SENSOR_OK,
          "binds start failure fixture");
    fake.fail_start_call = 1U;
    CHECK(AhtSensor_Initialize(&sensor) ==
          AHT_SENSOR_COMMUNICATION_FAILURE,
          "reports a bounded start/transport failure");
    CHECK(fake.stops == 0U,
          "does not issue STOP when START never succeeded");
}

int main(void)
{
    TestBindAndArguments();
    TestReadyMeasurementAndAddressing();
    TestStatusHandling();
    TestDecodeBoundariesAndRange();
    TestBusyPollingBounds();
    TestTransportErrorsAndCleanup();

    if (failures != 0U) {
        (void)fprintf(stderr, "aht_sensor: %u/%u checks failed\n",
                      failures, checks);
        return 1;
    }
    (void)printf("aht_sensor: %u checks passed\n", checks);
    return 0;
}
