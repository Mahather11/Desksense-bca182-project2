#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "optical_task.h"
#include "sensor_snapshot_ipc.h"

enum {
    REG_MODE = 0x00,
    REG_IR_LOW = 0x0a, REG_IR_HIGH, REG_ALS_LOW, REG_ALS_HIGH, REG_PS_LOW, REG_PS_HIGH,
    REG_ALS_CAL = 0x19,
    MAX_ATTEMPTS = 4
};

typedef struct {
    uint8_t fail_reg;
    unsigned remaining_failures;
    HwI2c2Result failure;
    unsigned denied_group;
    bool wrong_owner;
    bool write_fails;
    TickType_t transfer_ticks;
    TickType_t publish_ticks;
} Attempt;

static I2c2BusMutex s_mutex;
static bool s_owned;
static TickType_t s_now;
static TickType_t s_next;
static unsigned s_attempt_count, s_attempt, s_checks;
static unsigned s_takes, s_gives, s_reads, s_writes;
static unsigned s_group, s_group_io, s_low_group, s_mode_group;
static uint8_t s_low_reg, s_regs[256];
static unsigned s_conversion_delays, s_retry_delays;
static unsigned s_conversions[MAX_ATTEMPTS], s_retries[MAX_ATTEMPTS];
static OpticalSnapshot s_snapshots[MAX_ATTEMPTS];
static Attempt s_plan[MAX_ATTEMPTS];
static jmp_buf s_exit;

#define CHECK(expression) do { ++s_checks; assert(expression); } while (0)

void Fake_ConfigAssert(void)
{
    assert(false);
}

TickType_t xTaskGetTickCount(void)
{
    return s_now;
}

void vTaskDelay(TickType_t ticks)
{
    if (ticks == pdMS_TO_TICKS(AP3216C_FIRST_CONVERSION_MS) + 1U) {
        assert(!s_owned);
        ++s_conversion_delays;
    } else if (ticks == 6U) {
        assert(!s_owned);
        ++s_retry_delays;
    } else {
        assert(ticks == 2U && (!s_owned || s_group_io == 1U));
    }
    s_now += ticks;
}

void vTaskDelayUntil(TickType_t *last_wake, TickType_t period)
{
    assert(!s_owned);
    assert(period == OPTICAL_TASK_PERIOD_MS);
    *last_wake += period;
    s_next = *last_wake;
    assert((uint32_t)(s_next - s_now) <= period && s_next != s_now);
    if (++s_attempt == s_attempt_count) {
        longjmp(s_exit, 1);
    }
    s_now = s_next;
    s_group = 0U;
}

I2c2BusMutexResult I2c2BusMutex_Acquire(I2c2BusMutex *mutex, uint32_t timeout)
{
    assert(mutex == &s_mutex && !s_owned);
    assert(timeout == 50U);
    ++s_takes;
    ++s_group;
    s_group_io = 0U;
    if (s_group == s_plan[s_attempt].denied_group) {
        s_now += timeout;
        return I2C2_MUTEX_TIMEOUT;
    }
    s_owned = true;
    return I2C2_MUTEX_OK;
}

I2c2BusMutexResult I2c2BusMutex_IsOwnedByCurrentTask(I2c2BusMutex *mutex, bool *owned)
{
    assert(mutex == &s_mutex);
    *owned = s_owned && !s_plan[s_attempt].wrong_owner;
    return I2C2_MUTEX_OK;
}

I2c2BusMutexResult I2c2BusMutex_Release(I2c2BusMutex *mutex)
{
    assert(mutex == &s_mutex && s_owned);
    s_owned = false;
    ++s_gives;
    return I2C2_MUTEX_OK;
}

HwI2c2Result HwI2c2_ReadRegister(uint8_t address, uint8_t reg, uint8_t *data, uint16_t length)
{
    assert(s_owned && address == AP3216C_ADDRESS7 && length == 1U);
    assert(!s_plan[s_attempt].wrong_owner);
    if (reg >= REG_IR_LOW && reg <= REG_PS_HIGH) {
        if ((reg & 1U) == 0U) {
            s_low_reg = reg;
            s_low_group = s_group;
            assert(s_group_io == 0U);
        } else {
            assert(reg == s_low_reg + 1U && s_group == s_low_group && s_group_io == 1U);
        }
    }
    if (s_mode_group != 0U) {
        assert(reg == REG_MODE && s_group == s_mode_group && s_group_io == 1U);
        s_mode_group = 0U;
    }
    ++s_reads;
    ++s_group_io;
    Attempt *plan = &s_plan[s_attempt];
    s_now += plan->transfer_ticks;
    if (reg == plan->fail_reg && plan->remaining_failures != 0U) {
        --plan->remaining_failures;
        return plan->failure;
    }
    *data = s_regs[reg];
    return HW_I2C2_OK;
}

HwI2c2Result HwI2c2_WriteRegister(uint8_t address, uint8_t reg, const uint8_t *data, uint16_t length)
{
    assert(s_owned && address == AP3216C_ADDRESS7 && length == 1U);
    assert(!s_plan[s_attempt].wrong_owner && !s_group_io && reg == REG_MODE);
    assert(*data == 0U || *data == 3U);
    ++s_writes;
    ++s_group_io;
    s_now += s_plan[s_attempt].transfer_ticks;
    if (s_plan[s_attempt].write_fails) {
        return HW_I2C2_NACK;
    }
    s_mode_group = s_group;
    s_regs[reg] = *data;
    return HW_I2C2_OK;
}

SnapshotIpcResult SensorSnapshotIpc_PublishOptical(const OpticalSnapshot *snapshot)
{
    assert(!s_owned && s_attempt < MAX_ATTEMPTS);
    s_snapshots[s_attempt] = *snapshot;
    s_conversions[s_attempt] = s_conversion_delays;
    s_retries[s_attempt] = s_retry_delays;
    s_now += s_plan[s_attempt].publish_ticks;
    return SNAPSHOT_IPC_OK;
}

static void reset_fakes(void)
{
    memset(s_regs, 0, sizeof s_regs);
    memset(s_plan, 0, sizeof s_plan);
    memset(s_snapshots, 0, sizeof s_snapshots);
    for (unsigned i = 0; i < MAX_ATTEMPTS; ++i) {
        s_plan[i].transfer_ticks = 3U;
    }
    s_regs[REG_MODE] = 0U;
    s_regs[REG_ALS_CAL] = 0x40U;
    s_regs[REG_IR_LOW] = 2U;
    s_regs[REG_IR_HIGH] = 3U;
    s_regs[REG_ALS_LOW] = 0x34U;
    s_regs[REG_ALS_HIGH] = 0x12U;
    s_regs[REG_PS_LOW] = 0x83U;
    s_regs[REG_PS_HIGH] = 0x82U;
    s_now = 100U;
    s_owned = false;
    s_attempt = s_takes = s_gives = s_reads = s_writes = 0U;
    s_group = s_group_io = s_low_group = s_mode_group = 0U;
    s_conversion_delays = s_retry_delays = 0U;
}

static void run(HwI2c2Result startup, unsigned attempts)
{
    OpticalTaskConfig config = {.mutex = &s_mutex, .startup_bus_error = startup};
    s_attempt_count = attempts;
    if (setjmp(s_exit) == 0) {
        OpticalTask_Run(&config);
        assert(false);
    }
}

static void test_success_and_wrap(void)
{
    reset_fakes();
    s_now = UINT32_MAX - 100U;
    const TickType_t boot = s_now;
    run(HW_I2C2_OK, 2);
    const OpticalSnapshot *first = &s_snapshots[0], *second = &s_snapshots[1];
    CHECK(first->driver_error == AP3216C_OK);
    CHECK(first->sample.als.raw == 0x1234U && first->sample.lux_x10000 == 16310000U);
    CHECK(first->sample.ps.raw == 35U && first->sample.object_detected);
    CHECK(first->sample.ir.raw == 14U);
    CHECK(first->als.valid && first->proximity.valid && first->ir.valid);
    CHECK(first->meta.planned_tick == boot && first->meta.start_tick == boot);
    CHECK(first->meta.completion_tick < boot);
    CHECK(first->meta.execution_ticks == 276U && first->meta.response_ticks == 276U);
    CHECK(first->meta.release_jitter_ticks == 0U);
    CHECK(first->mutex_wait_ticks == 0U && first->mutex_owned_ticks == 53U);
    CHECK(first->mutex_owned_ticks_max == 8U && first->i2c2_transaction_ticks == 45U);
    CHECK(first->als.last_success_tick == first->meta.completion_tick);
    CHECK(second->meta.sequence == 2U && second->meta.planned_tick == boot + 1000U);
    CHECK(second->meta.deadline_misses == 0U && second->meta.skipped_periods == 0U);
    CHECK(s_takes == 15U && s_gives == s_takes && s_reads == 21U && s_writes == 1U);
    CHECK(s_conversion_delays == 1U && s_retry_delays == 0U);
}

static void test_failure_and_retry(void)
{
    reset_fakes();
    s_plan[0].write_fails = true;
    s_plan[1].fail_reg = REG_MODE;
    s_plan[1].remaining_failures = 1U;
    s_plan[1].failure = HW_I2C2_BUS_ERROR;
    run(HW_I2C2_OK, 3);
    CHECK(s_snapshots[0].driver_error == AP3216C_COMMUNICATION_FAILURE);
    CHECK(s_snapshots[0].bus_error == HW_I2C2_NACK);
    CHECK(!s_snapshots[0].als.has_successful_sample && !s_snapshots[0].proximity.valid);
    CHECK(s_snapshots[1].bus_error == HW_I2C2_BUS_ERROR);
    CHECK(s_snapshots[1].meta.communication_errors == 2U);
    CHECK(s_snapshots[2].als.valid && s_snapshots[2].driver_error == AP3216C_OK);
    CHECK(s_snapshots[2].meta.acquisition_failures == 2U && s_writes == 2U);
    CHECK(s_conversions[0] == 0U && s_conversions[1] == 0U && s_conversions[2] == 1U);
    CHECK(s_snapshots[2].meta.planned_tick - s_snapshots[0].meta.planned_tick == 2000U);
    CHECK(s_takes == s_gives && !s_owned);
}

static void test_partial_and_saturation(void)
{
    reset_fakes();
    s_regs[REG_MODE] = 3U;
    s_regs[REG_ALS_LOW] = 0xffU;
    s_regs[REG_ALS_HIGH] = 0xffU;
    s_regs[REG_IR_LOW] = 0x80U;
    s_plan[1].fail_reg = REG_PS_HIGH;
    s_plan[1].failure = HW_I2C2_NACK;
    s_plan[1].remaining_failures = 2U;
    s_plan[2].fail_reg = REG_PS_HIGH;
    s_plan[2].failure = HW_I2C2_NACK;
    s_plan[2].remaining_failures = 1U;
    run(HW_I2C2_OK, 3);
    const OpticalSnapshot *first = &s_snapshots[0], *partial = &s_snapshots[1];
    CHECK(first->als.valid && first->sample.als_full_scale && !first->sample.lux_available);
    CHECK(first->sample.ir_overflow && !first->ir.has_successful_sample);
    CHECK(first->proximity.valid && partial->als.valid && partial->meta.validity.valid);
    CHECK(!partial->proximity.valid && partial->sample.ps.bus_result == HW_I2C2_NACK);
    CHECK(partial->proximity.last_success_tick == first->proximity.last_success_tick);
    CHECK(partial->als.last_success_tick == partial->meta.completion_tick);
    CHECK(partial->meta.communication_errors == 2U && s_retries[1] == 1U);
    CHECK(SensorSnapshot_Status(partial->proximity, partial->meta.completion_tick,
                                SENSOR_OPTICAL_STALE_TICKS) == SENSOR_SAMPLE_INVALID);
    CHECK(SensorSnapshot_Status(partial->proximity, first->proximity.last_success_tick + 3000U,
                                SENSOR_OPTICAL_STALE_TICKS) == SENSOR_SAMPLE_STALE);
    CHECK(s_snapshots[2].proximity.valid && s_snapshots[2].meta.communication_errors == 3U);
    CHECK(s_retries[2] == 2U && s_takes == s_gives);

    reset_fakes();
    s_regs[REG_PS_LOW] = 0xc3U;
    run(HW_I2C2_OK, 1);
    CHECK(s_snapshots[0].sample.ps_overflow && !s_snapshots[0].proximity.valid);
    CHECK(s_snapshots[0].ir.valid && s_snapshots[0].als.valid);
    CHECK(!s_snapshots[0].sample.object_detected && s_snapshots[0].meta.communication_errors == 0U);
}

static void test_mutex_and_startup_failure(void)
{
    reset_fakes();
    s_plan[0].denied_group = 1U;
    s_plan[2].denied_group = 2U;
    s_plan[3].wrong_owner = true;
    run(HW_I2C2_OK, 4);
    CHECK(s_snapshots[0].mutex_error == I2C2_MUTEX_TIMEOUT);
    CHECK(s_snapshots[0].meta.mutex_timeouts == 1U && s_snapshots[0].mutex_wait_ticks == 50U);
    CHECK(s_snapshots[0].i2c2_transaction_ticks == 0U && s_snapshots[0].mutex_owned_ticks == 0U);
    CHECK(s_snapshots[0].meta.communication_errors == 0U && s_conversions[0] == 0U);
    CHECK(s_snapshots[1].driver_error == AP3216C_OK && s_conversions[1] == 1U);
    CHECK(!s_snapshots[2].als.valid && s_snapshots[2].proximity.valid && s_snapshots[2].ir.valid);
    CHECK(s_snapshots[2].als.last_success_tick == s_snapshots[1].meta.completion_tick);
    CHECK(s_snapshots[2].meta.mutex_timeouts == 2U && s_snapshots[2].mutex_wait_ticks == 50U);
    CHECK(s_snapshots[3].mutex_error == I2C2_MUTEX_OWNER_MISMATCH);
    CHECK(s_snapshots[3].i2c2_transaction_ticks == 0U && s_snapshots[3].meta.communication_errors == 0U);
    CHECK(s_takes == s_gives + 2U && s_retry_delays == 0U);

    reset_fakes();
    run(HW_I2C2_SDA_HELD_LOW, 2);
    CHECK(s_snapshots[0].startup_bus_error == HW_I2C2_SDA_HELD_LOW);
    CHECK(s_snapshots[1].driver_error == AP3216C_NOT_INITIALIZED);
    CHECK(s_snapshots[1].meta.acquisition_failures == 2U && s_snapshots[1].meta.sequence == 2U);
    CHECK(s_snapshots[1].meta.mutex_timeouts == 0U && s_takes == 0U);
    CHECK(s_reads == 0U && s_writes == 0U && s_conversions[1] == 0U);
}

static void test_overrun(void)
{
    reset_fakes();
    s_plan[0].transfer_ticks = 110U;
    s_plan[0].publish_ticks = 1100U;
    run(HW_I2C2_OK, 2);
    CHECK(s_snapshots[0].meta.execution_ticks == 1881U);
    CHECK(s_snapshots[0].meta.deadline_misses == 1U && s_snapshots[0].meta.skipped_periods == 1U);
    CHECK(s_snapshots[1].meta.planned_tick == 3100U && s_snapshots[1].meta.start_tick == 3100U);
    CHECK(s_snapshots[1].meta.skipped_periods == 2U && s_snapshots[1].meta.deadline_misses == 1U);
    CHECK(s_snapshots[1].meta.sequence == 2U && s_next == 4100U);
}

int main(void)
{
    test_success_and_wrap();
    test_failure_and_retry();
    test_partial_and_saturation();
    test_mutex_and_startup_failure();
    test_overrun();
    printf("Optical task: %u checks passed\n", s_checks);
    return 0;
}
