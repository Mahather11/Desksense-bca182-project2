#include "environmental_task.h"
#include "periodic_acquisition.h"
#include "sensor_snapshot_ipc.h"
#include "soft_i2c_stm32.h"

#include "FreeRTOS.h"
#include "task.h"

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { \
    ++checks; \
    if (!(expr)) { \
        fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

typedef struct {
    bool fail_bus_setup;
    bool nack_trigger;
    bool invalid_temperature;
    uint8_t initial_status;
    unsigned busy_reads;
    TickType_t jitter;
    TickType_t frame_delay;
    TickType_t publish_delay;
} Attempt;

typedef struct {
    EnvironmentalSnapshot snapshot;
    TickType_t waits[8];
    unsigned wait_count;
    unsigned readiness_reads;
    unsigned measurement_reads;
    unsigned triggers;
    unsigned bus_setups;
} Observation;

static unsigned checks;
static jmp_buf done;
static const Attempt *attempts;
static unsigned attempt_count, current_attempt;
static TickType_t tick;
static Observation seen[5];
static bool wire_active, triggered;
static uint8_t wire_address;
static unsigned writes, reads;

static const Attempt *attempt(void) { return &attempts[current_attempt]; }
static Observation *observation(void) { return &seen[current_attempt]; }

void Fake_ConfigAssert(void)
{
    CHECK(false);
}

TickType_t xTaskGetTickCount(void)
{
    return tick;
}

void vTaskDelay(TickType_t ticks)
{
    Observation *record = observation();
    if (wire_active || record->wait_count == sizeof record->waits / sizeof record->waits[0]) {
        abort();
    }
    record->waits[record->wait_count++] = ticks;
    tick += ticks;
}

void vTaskDelayUntil(TickType_t *anchor, TickType_t period)
{
    const TickType_t elapsed = tick - *anchor;
    CHECK(period == ENVIRONMENTAL_TASK_PERIOD_MS && elapsed < period);
    *anchor += period;
    if (++current_attempt == attempt_count) {
        longjmp(done, 1);
    }
    tick = *anchor + attempt()->jitter;
    triggered = false;
}

/* The test links the real AHT driver and bridge. These mocks exercise the
 * task's observable use of the independent software-I2C port. */
SoftI2c_Result SoftI2cStm32_Init(SoftI2c_Bus *bus)
{
    if (bus == NULL || wire_active) {
        abort();
    }
    ++observation()->bus_setups;
    return attempt()->fail_bus_setup ? SOFT_I2C_TIMER_UNAVAILABLE : SOFT_I2C_OK;
}

SoftI2c_Result SoftI2c_Start(SoftI2c_Bus *bus)
{
    if (bus == NULL || wire_active) {
        abort();
    }
    wire_active = true;
    writes = reads = 0U;
    return SOFT_I2C_OK;
}

SoftI2c_Result SoftI2c_WriteByte(SoftI2c_Bus *bus, uint8_t value)
{
    static const uint8_t trigger[] = {0xACU, 0x33U, 0x00U};
    if (bus == NULL || !wire_active) {
        abort();
    }
    if (writes++ == 0U) {
        if (value != 0x70U && value != 0x71U) {
            abort();
        }
        wire_address = value;
        if (value == 0x70U) {
            ++observation()->triggers;
            if (attempt()->nack_trigger) {
                return SOFT_I2C_DATA_NACK;
            }
        }
    } else {
        if (wire_address != 0x70U || writes > 4U || value != trigger[writes - 2U]) {
            abort();
        }
    }
    return SOFT_I2C_OK;
}

SoftI2c_Result SoftI2c_ReadByte(SoftI2c_Bus *bus, bool acknowledge, uint8_t *value)
{
    static const uint8_t frame[] = {0x18U, 0x80U, 0x00U, 0x06U, 0x00U, 0x00U};
    if (bus == NULL || value == NULL || !wire_active || wire_address != 0x71U) {
        abort();
    }

    if (!triggered) {
        if (reads != 0U || acknowledge) {
            abort();
        }
        ++observation()->readiness_reads;
        *value = attempt()->initial_status;
    } else {
        if (reads >= sizeof frame || acknowledge != (reads < sizeof frame - 1U)) {
            abort();
        }
        if (reads == 0U) {
            ++observation()->measurement_reads;
        }
        *value = frame[reads];
        if (reads == 0U && observation()->measurement_reads <= attempt()->busy_reads) {
            *value |= 0x80U;
        }
        if (reads == 3U && attempt()->invalid_temperature) {
            *value = 0U;
        }
    }
    ++reads;
    return SOFT_I2C_OK;
}

SoftI2c_Result SoftI2c_Stop(SoftI2c_Bus *bus)
{
    if (bus == NULL || !wire_active) {
        abort();
    }
    wire_active = false;
    if (wire_address == 0x70U && writes == 4U) {
        triggered = true;
    }
    if (wire_address == 0x71U && reads == 6U) {
        tick += attempt()->frame_delay;
    }
    return SOFT_I2C_OK;
}

SnapshotIpcResult SensorSnapshotIpc_PublishEnvironmental(const EnvironmentalSnapshot *value)
{
    if (wire_active || value == NULL) {
        abort();
    }
    observation()->snapshot = *value;
    tick += attempt()->publish_delay;
    return SNAPSHOT_IPC_OK;
}

static void run_cycles(const Attempt *plan, unsigned count, TickType_t start)
{
    if (count == 0U || count > sizeof seen / sizeof seen[0]) {
        abort();
    }
    attempts = plan;
    attempt_count = count;
    current_attempt = 0U;
    tick = start;
    wire_active = triggered = false;
    memset(seen, 0, sizeof seen);
    if (setjmp(done) == 0) {
        EnvironmentalTask_Run(NULL);
        abort();
    }
}

static void normal_and_invalid_measurements(void)
{
    static const Attempt plan[] = {
        {.initial_status = 0x18U},
        {.invalid_temperature = true, .jitter = 3U},
        {.busy_reads = 2U}
    };
    run_cycles(plan, 3U, 100U);

    const EnvironmentalSnapshot *first = &seen[0].snapshot;
    CHECK(seen[0].bus_setups == 1U && seen[0].readiness_reads == 1U && seen[0].triggers == 1U);
    CHECK(seen[0].wait_count == 3U && seen[0].waits[0] == 101U &&
          seen[0].waits[1] == 11U && seen[0].waits[2] == 81U);
    CHECK(first->meta.sequence == 1U && first->driver_error == AHT_SENSOR_OK);
    CHECK(first->sample.temperature_celsius == 25.0f && first->sample.humidity_percent == 50.0f);
    CHECK(first->meta.planned_tick == 100U && first->meta.start_tick == 100U &&
          first->meta.completion_tick == 293U && first->meta.validity.last_success_tick == 293U);

    const EnvironmentalSnapshot *second = &seen[1].snapshot;
    CHECK(second->meta.sequence == 2U && second->driver_error == AHT_SENSOR_OUT_OF_COMMON_RANGE);
    CHECK(second->meta.planned_tick == 2100U && second->meta.start_tick == 2103U &&
          second->meta.execution_ticks == 92U && second->meta.release_jitter_ticks == 3U &&
          second->meta.response_ticks == 95U && second->meta.deadline_misses == 0U);
    CHECK(second->meta.acquisition_failures == 1U && second->meta.communication_errors == 0U &&
          second->meta.validity.last_success_tick == 293U && !second->meta.validity.valid);
    CHECK(SensorSnapshot_Status(second->meta.validity, 6292U, SENSOR_ENVIRONMENT_STALE_TICKS)
          == SENSOR_SAMPLE_INVALID);
    CHECK(SensorSnapshot_Status(second->meta.validity, 6293U, SENSOR_ENVIRONMENT_STALE_TICKS)
          == SENSOR_SAMPLE_STALE);

    const EnvironmentalSnapshot *third = &seen[2].snapshot;
    CHECK(third->meta.sequence == 3U && third->meta.validity.valid &&
          third->meta.planned_tick == 4100U && third->meta.completion_tick == 4214U);
    CHECK(seen[2].bus_setups == 0U && seen[2].readiness_reads == 0U &&
          seen[2].measurement_reads == 3U && seen[2].wait_count == 4U &&
          seen[2].waits[2] == 11U && seen[2].waits[3] == 11U);
    CHECK(third->meta.validity.last_success_tick == 4214U &&
          third->meta.skipped_periods == 0U && third->meta.mutex_timeouts == 0U);
}

static void bounded_readiness_retries(void)
{
    static const Attempt plan[] = {
        {.fail_bus_setup = true},
        {.initial_status = 0x10U},
        {.initial_status = 0x18U},
        {.nack_trigger = true},
        {.initial_status = 0x18U}
    };
    run_cycles(plan, 5U, 0U);

    CHECK(seen[0].snapshot.driver_error == AHT_SENSOR_COMMUNICATION_FAILURE &&
          seen[0].bus_setups == 1U && seen[0].readiness_reads == 0U && seen[0].triggers == 0U);
    CHECK(seen[1].snapshot.driver_error == AHT_SENSOR_INITIALIZATION_REQUIRED &&
          seen[1].snapshot.meta.planned_tick == 2000U && seen[1].snapshot.meta.completion_tick == 2101U &&
          seen[1].bus_setups == 1U && seen[1].readiness_reads == 1U && seen[1].triggers == 0U);
    CHECK(seen[1].snapshot.meta.acquisition_failures == 2U &&
          seen[1].snapshot.meta.communication_errors == 1U);
    CHECK(SensorSnapshot_Status(seen[1].snapshot.meta.validity, 10000U, SENSOR_ENVIRONMENT_STALE_TICKS)
          == SENSOR_SAMPLE_NEVER_SUCCESSFUL);
    CHECK(seen[2].readiness_reads == 1U && seen[2].bus_setups == 0U &&
          seen[2].snapshot.meta.validity.last_success_tick == 4092U);
    CHECK(seen[3].snapshot.driver_error == AHT_SENSOR_ADDRESS_NACK &&
          seen[3].readiness_reads == 0U && seen[3].snapshot.meta.validity.last_success_tick == 4092U);
    CHECK(seen[4].readiness_reads == 1U && seen[4].snapshot.meta.validity.valid &&
          seen[4].snapshot.meta.sequence == 5U && seen[4].snapshot.meta.validity.last_success_tick == 8092U);
    CHECK(seen[4].snapshot.meta.acquisition_failures == 3U &&
          seen[4].snapshot.meta.communication_errors == 2U);
}

static void wrap_and_overrun(void)
{
    static const Attempt plan[] = {
        {.initial_status = 0x18U, .frame_delay = 4300U},
        {.frame_delay = 1908U, .publish_delay = 2100U},
        {0}
    };
    const TickType_t epoch = UINT32_MAX - 1000U;
    run_cycles(plan, 3U, epoch);

    const SensorSnapshotMeta *first = &seen[0].snapshot.meta;
    const SensorSnapshotMeta *second = &seen[1].snapshot.meta;
    const SensorSnapshotMeta *third = &seen[2].snapshot.meta;
    CHECK(first->planned_tick == epoch && first->completion_tick == 3492U &&
          first->execution_ticks == 4493U && first->response_ticks == 4493U &&
          first->deadline_misses == 1U && first->skipped_periods == 2U);
    CHECK(second->planned_tick == 4999U && second->start_tick == 4999U &&
          second->completion_tick == 6999U && second->response_ticks == 2000U &&
          second->deadline_misses == 1U && second->skipped_periods == 3U);
    CHECK(third->planned_tick == 10999U && third->start_tick == 10999U &&
          third->deadline_misses == 1U && third->skipped_periods == 4U);
}

int main(void)
{
    normal_and_invalid_measurements();
    bounded_readiness_retries();
    wrap_and_overrun();
    printf("Environmental task: %u checks passed\n", checks);
    return EXIT_SUCCESS;
}
