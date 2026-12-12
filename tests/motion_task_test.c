#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "motion_task.h"
#include "sensor_snapshot_ipc.h"

enum {
    REG_SETTINGS = 0x19, REG_RANGE = 0x1c, REG_STATUS = 0x3a, REG_FRAME = 0x3b,
    REG_WHO = 0x75, ADDRESS = 0x68, MAX_SAMPLES = 8
};
typedef struct {
    unsigned ready_poll;
    unsigned timeout_group;
    unsigned contend_group;
    unsigned contention_ticks;
    unsigned ready_cost;
    unsigned post_cost;
    unsigned burst_cost;
    unsigned publish_ticks;
    unsigned release_jitter;
    bool bad_settings;
    bool overrun;
    bool clipped;
    bool moving;
    bool busy_stop;
    bool low_during_stop;
    bool wrong_owner;
    bool fail_wake_write;
    bool fail_burst_once;
    bool fail_post;
} Scene;

static I2c2BusMutex s_mutex;
static Scene s_scenes[MAX_SAMPLES];
static MotionSnapshot s_reports[MAX_SAMPLES];
static uint8_t s_registers[256];
static TickType_t s_now, s_next;
static unsigned s_count, s_expected, s_checks, s_hardware_calls, s_bursts, s_writes;
static unsigned s_locks, s_releases, s_steady_group, s_clear_reads, s_polls, s_ready_group;
static unsigned s_unlocked_delays, s_stop_delays, s_retry_waits, s_extra_startup_delays;
static unsigned s_burst_failures, s_id_reads;
static uint32_t s_max_wait;
static bool s_owned, s_initialized, s_group_has_poll, s_post_pending, s_frame_active;
static bool s_stop_margin;
static jmp_buf s_exit;

#define CHECK(condition) do { ++s_checks; assert(condition); } while (0)

static Scene *scene(void)
{
    assert(s_count < MAX_SAMPLES);
    return &s_scenes[s_count];
}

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
    if (s_owned) {
        assert(s_stop_margin && ticks == 2U);
        s_stop_margin = false;
        ++s_stop_delays;
    } else {
        ++s_unlocked_delays;
        if (ticks == 101U) {
            s_initialized = true;
        } else if (ticks == 1000U) {
            ++s_retry_waits;
            if (s_count == s_expected) {
                longjmp(s_exit, 1);
            }
            s_steady_group = 0;
        } else if (ticks == 111U || ticks == 7U) {
            ++s_extra_startup_delays;
        } else {
            assert(ticks == 3U);
            /* Readiness and retry delays must be outside the mutex. */
        }
    }
    s_now += ticks;
}

void vTaskDelayUntil(TickType_t *anchor, TickType_t period)
{
    assert(!s_owned && period == 100U);
    *anchor += period;
    s_next = *anchor;
    assert((uint32_t)(s_next - s_now) <= period && s_next != s_now);
    if (s_count == s_expected) {
        longjmp(s_exit, 1);
    }
    s_now = s_next + s_scenes[s_count].release_jitter;
    s_steady_group = 0U;
}

I2c2BusMutexResult I2c2BusMutex_Acquire(I2c2BusMutex *mutex, uint32_t wait)
{
    assert(mutex == &s_mutex && !s_owned && wait <= 50U);
    if (s_initialized) {
        ++s_steady_group;
        if (s_steady_group == scene()->timeout_group) {
            s_max_wait = wait;
            s_now += wait;
            return I2C2_MUTEX_TIMEOUT;
        }
        if (s_steady_group == scene()->contend_group) {
            assert(wait >= scene()->contention_ticks);
            s_now += scene()->contention_ticks;
        }
    }
    ++s_locks;
    s_owned = true;
    s_group_has_poll = false;
    if (scene()->busy_stop) {
        s_stop_margin = true;
    }
    return I2C2_MUTEX_OK;
}

I2c2BusMutexResult I2c2BusMutex_IsOwnedByCurrentTask(I2c2BusMutex *mutex, bool *owned)
{
    assert(mutex == &s_mutex);
    *owned = s_owned && !scene()->wrong_owner;
    return I2C2_MUTEX_OK;
}

I2c2BusMutexResult I2c2BusMutex_Release(I2c2BusMutex *mutex)
{
    assert(mutex == &s_mutex && s_owned);
    ++s_releases;
    s_owned = false;
    if (s_post_pending) {
        /* An error after a burst still has to drop the whole group. */
        s_post_pending = false;
    }
    return I2C2_MUTEX_OK;
}

HwI2c2Result HwI2c2_GetBusState(HwI2c2BusState *state)
{
    assert(s_owned && !scene()->wrong_owner);
    const bool low = s_stop_margin && scene()->low_during_stop;
    *state = (HwI2c2BusState){.scl_high=true, .sda_high=!low, .busy=s_stop_margin};
    return low ? HW_I2C2_LINES_LOW : s_stop_margin ? HW_I2C2_BUSY : HW_I2C2_OK;
}

static void signed_word(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)(value >> 8U);
    bytes[1] = (uint8_t)value;
}

HwI2c2Result HwI2c2_ReadRegister(uint8_t addr, uint8_t reg, uint8_t *data, uint16_t len)
{
    assert(s_owned && !s_stop_margin && addr == ADDRESS && !scene()->wrong_owner);
    ++s_hardware_calls;
    ++s_now;
    if (reg == REG_WHO) {
        ++s_id_reads;
    }
    if (reg == REG_SETTINGS && len == 5U) {
        s_frame_active = false;
        s_clear_reads = s_polls = 0U;
        if (scene()->bad_settings) {
            s_registers[REG_RANGE] = 0x08U;
        }
    }
    if (reg == REG_STATUS && len == 1U) {
        if (s_post_pending) {
            assert(s_group_has_poll && s_locks == s_ready_group);
            s_post_pending = false;
            s_frame_active = false;
            s_now += scene()->post_cost;
            if (scene()->fail_post) {
                return HW_I2C2_NACK;
            }
            data[0] = (scene()->overrun && s_clear_reads == 1U) ? 1U : 0U;
        } else if (!s_frame_active) {
            ++s_clear_reads;
            s_polls = 0U;
            s_frame_active = true;
            data[0] = 0U;
        } else {
            data[0] = ++s_polls >= scene()->ready_poll ? 1U : 0U;
            if (data[0] != 0U) {
                s_ready_group = s_locks;
                s_group_has_poll = true;
                s_now += scene()->ready_cost;
            }
        }
        return HW_I2C2_OK;
    }
    if (reg == REG_FRAME && len == ICM20608_FRAME_BYTES) {
        assert(s_group_has_poll && s_locks == s_ready_group && !s_post_pending);
        ++s_bursts;
        s_now += scene()->burst_cost;
        if (scene()->fail_burst_once && s_clear_reads == 1U) {
            ++s_burst_failures;
            s_frame_active = false;
            return HW_I2C2_NACK;
        }
        memset(data, 0, len);
        signed_word(data + 4, scene()->clipped ? 0x7fffU : 16384U);
        signed_word(data + 8, scene()->moving ? 2620U : 0U);
        s_post_pending = true;
        return HW_I2C2_OK;
    }
    memcpy(data, s_registers + reg, len);
    return HW_I2C2_OK;
}

HwI2c2Result HwI2c2_WriteRegister(uint8_t addr, uint8_t reg, const uint8_t *data, uint16_t len)
{
    assert(s_owned && !s_stop_margin && addr == ADDRESS && len == 1U);
    assert(s_registers[REG_WHO] == ICM20608_EXPECTED_ID && s_id_reads != 0U);
    ++s_hardware_calls;
    ++s_writes;
    ++s_now;
    if (scene()->fail_wake_write && reg == 0x6bU) {
        return HW_I2C2_NACK;
    }
    s_registers[reg] = data[0];
    return HW_I2C2_OK;
}

SnapshotIpcResult SensorSnapshotIpc_PublishMotion(const MotionSnapshot *snapshot)
{
    assert(!s_owned && s_count < s_expected);
    assert(s_locks == s_releases);
    s_now += scene()->publish_ticks;
    s_reports[s_count++] = *snapshot;
    return SNAPSHOT_IPC_OK;
}

static void reset_fakes(void)
{
    memset(s_scenes, 0, sizeof s_scenes);
    memset(s_reports, 0, sizeof s_reports);
    memset(s_registers, 0, sizeof s_registers);
    for (unsigned i = 0U; i < MAX_SAMPLES; ++i) {
        s_scenes[i].ready_poll = 1U;
    }
    s_registers[REG_WHO] = ICM20608_EXPECTED_ID;
    s_now = 100U;
    s_count = s_hardware_calls = s_bursts = s_writes = 0U;
    s_locks = s_releases = s_steady_group = s_clear_reads = s_polls = s_ready_group = 0U;
    s_unlocked_delays = s_stop_delays = s_retry_waits = s_extra_startup_delays = 0U;
    s_burst_failures = s_id_reads = 0U;
    s_max_wait = 0U;
    s_owned = s_initialized = s_group_has_poll = s_post_pending = s_frame_active = false;
    s_stop_margin = false;
}

static void run(HwI2c2Result startup, unsigned reports)
{
    MotionTaskConfig config = {.mutex=&s_mutex, .startup_bus_error=startup};
    s_expected = reports;
    if (setjmp(s_exit) == 0) {
        MotionTask_Run(&config);
        assert(false);
    }
    assert(s_count == reports && !s_owned && s_locks == s_releases);
}

static void test_ready_and_hysteresis(void)
{
    reset_fakes();
    s_scenes[0].moving = s_scenes[1].moving = s_scenes[2].moving = true;
    run(HW_I2C2_OK, 6);
    CHECK(s_id_reads == 1U && s_writes == 8U);
    CHECK(s_extra_startup_delays == 2U && s_unlocked_delays >= 9U);
    CHECK(s_registers[0x19] == 9U && s_registers[0x1a] == 6U);
    CHECK(s_registers[0x1b] == 0U && s_registers[0x1c] == 0U && s_registers[0x1d] == 6U);
    CHECK(s_registers[0x38] == 1U && s_registers[0x6b] == 1U);
    CHECK(s_bursts == 6U && s_reports[0].driver_error == ICM20608_OK);
    CHECK(s_reports[0].sample.accel_g[2] == 1.0f && s_reports[0].sample.gyro_dps[0] == 20.0f);
    CHECK(s_reports[0].accel_deviation_g == 0.0f && s_reports[0].sample.die_temp_c == 25.0f);
    CHECK(s_reports[0].meta.validity.valid && !s_reports[0].initializing);
    CHECK(s_reports[0].meta.response_ticks == 8U && s_reports[0].meta.release_jitter_ticks == 0U);
    CHECK(s_reports[0].mutex_owned_ticks == 5U && s_reports[0].mutex_owned_ticks_max == 3U);
    CHECK(s_reports[0].i2c2_transaction_ticks == 5U && s_reports[0].mutex_wait_ticks == 0U);
    CHECK(!s_reports[0].motion_active && s_reports[1].motion_active);
    CHECK(s_reports[1].event_count == 1U && s_reports[2].event_count == 1U);
    CHECK(s_reports[3].motion_active && s_reports[4].motion_active && !s_reports[5].motion_active);
    CHECK(s_reports[5].event_count == 1U && s_reports[5].has_event);
    CHECK(s_reports[5].latest_event_tick == s_reports[1].meta.completion_tick);
    CHECK(s_reports[5].meta.sequence == 6U && s_reports[5].meta.deadline_misses == 0U);
}

static void test_failed_initialization(void)
{
    reset_fakes();
    run(HW_I2C2_SDA_HELD_LOW, 2U);
    CHECK(s_writes == 0U && s_locks == 0U && s_hardware_calls == 0U);
    CHECK(s_reports[0].driver_error == ICM20608_NOT_INITIALIZED);
    CHECK(s_reports[1].bus_error == HW_I2C2_SDA_HELD_LOW && s_reports[1].initialization_failures == 2U);
    CHECK(s_reports[1].initializing && !s_reports[1].meta.validity.has_successful_sample);
    CHECK(s_reports[1].meta.planned_tick - s_reports[0].meta.completion_tick == 1000U);

    reset_fakes();
    s_registers[REG_WHO] = 0x70U;
    run(HW_I2C2_OK, 2U);
    CHECK(s_id_reads == 2U && s_writes == 0U && s_retry_waits == 2U);
    CHECK(s_reports[0].driver_error == ICM20608_ID_MISMATCH);
    CHECK(s_reports[1].meta.communication_errors == 0U && s_reports[1].meta.deadline_misses == 0U);

    reset_fakes();
    s_scenes[0].fail_wake_write = true;
    run(HW_I2C2_OK, 2U);
    CHECK(s_reports[0].driver_error == ICM20608_COMMUNICATION_FAILURE && s_reports[0].initializing);
    CHECK(s_reports[0].bus_error == HW_I2C2_NACK && s_reports[0].meta.communication_errors == 1U);
    CHECK(s_reports[1].driver_error == ICM20608_OK && !s_reports[1].initializing && s_id_reads == 2U);
    CHECK(s_reports[1].initialization_failures == 1U && s_reports[1].meta.deadline_misses == 0U);
}

static void test_invalid_measurements(void)
{
    reset_fakes();
    s_scenes[0].moving = s_scenes[1].moving = true;
    s_scenes[2].clipped = true;
    s_scenes[3].ready_poll = 9U;
    s_scenes[4].moving = s_scenes[5].moving = true;
    run(HW_I2C2_OK, 6U);
    CHECK(s_reports[2].driver_error == ICM20608_CLIPPED && s_reports[2].clipped);
    CHECK(s_reports[2].sample.raw_available && s_reports[2].sample.accel_raw[2] == 32767);
    CHECK(!s_reports[2].meta.validity.valid && !s_reports[2].motion_active);
    CHECK(s_reports[3].driver_error == ICM20608_DATA_NOT_READY && !s_reports[3].clipped);
    CHECK(s_reports[3].meta.validity.last_success_tick == s_reports[1].meta.completion_tick);
    CHECK(s_reports[3].event_count == 1U && s_reports[3].meta.acquisition_failures == 2U);
    CHECK(!s_reports[4].motion_active && s_reports[5].motion_active && s_reports[5].event_count == 2U);
    CHECK(SensorSnapshot_Status(s_reports[3].meta.validity,
                                s_reports[3].meta.validity.last_success_tick + 500U,
                                SENSOR_MOTION_STALE_TICKS) == SENSOR_SAMPLE_STALE);

    reset_fakes();
    s_scenes[0].bad_settings = true;
    run(HW_I2C2_OK, 2U);
    CHECK(s_reports[0].driver_error == ICM20608_CONFIG_MISMATCH && !s_reports[0].meta.validity.valid);
    CHECK(s_reports[1].driver_error == ICM20608_OK && s_id_reads == 2U && s_bursts == 1U);
}

static void test_groups_and_errors(void)
{
    reset_fakes();
    s_scenes[0].fail_burst_once = true;
    s_scenes[1].overrun = true;
    s_scenes[2].fail_post = true;
    run(HW_I2C2_OK, 3U);
    CHECK(s_bursts == 6U && s_burst_failures == 1U);
    CHECK(s_reports[0].driver_error == ICM20608_OK && s_reports[0].meta.communication_errors == 1U);
    CHECK(s_reports[1].driver_error == ICM20608_OK && s_reports[1].meta.communication_errors == 1U);
    CHECK(s_reports[2].driver_error == ICM20608_COMMUNICATION_FAILURE);
    CHECK(s_reports[2].meta.communication_errors == 3U && s_reports[2].bus_error == HW_I2C2_NACK);
    CHECK(!s_reports[2].meta.validity.valid && !s_reports[2].sample.raw_available);

    reset_fakes();
    s_scenes[0].busy_stop = true;
    s_scenes[0].low_during_stop = true;
    s_scenes[0].contend_group = 2U;
    s_scenes[0].contention_ticks = 9U;
    s_scenes[1].timeout_group = 3U;
    run(HW_I2C2_OK, 2U);
    CHECK(s_reports[0].driver_error == ICM20608_OK && s_stop_delays > 0U);
    CHECK(s_reports[0].mutex_wait_ticks == 9U && s_reports[0].mutex_owned_ticks > 5U);
    CHECK(s_reports[1].driver_error == ICM20608_MUTEX_UNAVAILABLE);
    CHECK(s_reports[1].mutex_error == I2C2_MUTEX_TIMEOUT && s_reports[1].meta.mutex_timeouts == 1U);
    CHECK(s_reports[1].mutex_wait_ticks == 50U && s_reports[1].meta.communication_errors == 0U);

    reset_fakes();
    s_scenes[1].wrong_owner = true;
    run(HW_I2C2_OK, 2U);
    CHECK(s_reports[1].driver_error == ICM20608_MUTEX_UNAVAILABLE);
    CHECK(s_reports[1].mutex_error == I2C2_MUTEX_OWNER_MISMATCH && s_reports[1].i2c2_transaction_ticks == 0U);
    CHECK(s_bursts == 1U);
}

static void test_budget_and_wrap(void)
{
    reset_fakes();
    s_scenes[0].ready_cost = 45U;
    s_scenes[1].burst_cost = 72U;
    s_scenes[2].post_cost = 120U;
    s_scenes[2].publish_ticks = 92U;
    s_scenes[3].release_jitter = 75U;
    run(HW_I2C2_OK, 5U);
    CHECK(s_reports[0].driver_error == ICM20608_BUDGET_EXHAUSTED && s_reports[0].i2c2_transaction_ticks == 48U);
    CHECK(s_reports[1].driver_error == ICM20608_BUDGET_EXHAUSTED && !s_reports[1].sample.raw_available);
    CHECK(s_reports[2].driver_error == ICM20608_BUDGET_EXHAUSTED && s_reports[2].meta.deadline_misses == 1U);
    CHECK(s_reports[3].meta.skipped_periods == 2U && s_reports[3].meta.release_jitter_ticks == 75U);
    CHECK(s_reports[3].driver_error == ICM20608_BUDGET_EXHAUSTED && s_reports[3].i2c2_transaction_ticks == 0U);
    CHECK(s_reports[4].driver_error == ICM20608_OK && s_reports[4].budget_exhaustions == 4U);
    CHECK(s_reports[4].meta.deadline_misses == 1U && s_bursts == 3U);

    reset_fakes();
    s_scenes[0].post_cost = 70U;
    s_scenes[0].fail_post = true;
    run(HW_I2C2_OK, 1U);
    CHECK(s_reports[0].driver_error == ICM20608_BUDGET_EXHAUSTED && s_bursts == 1U);
    CHECK(s_reports[0].meta.deadline_misses == 0U && s_reports[0].meta.communication_errors == 1U);

    reset_fakes();
    s_scenes[1].release_jitter = 60U;
    s_scenes[1].timeout_group = 1U;
    run(HW_I2C2_OK, 2U);
    CHECK(s_max_wait == 12U && s_reports[1].mutex_wait_ticks == 12U);
    CHECK(s_reports[1].driver_error == ICM20608_MUTEX_UNAVAILABLE && s_bursts == 1U);

    reset_fakes();
    s_scenes[0].post_cost = 92U;
    run(HW_I2C2_OK, 2U);
    CHECK(s_reports[0].meta.response_ticks == 100U && s_reports[0].meta.validity.valid);
    CHECK(s_reports[0].meta.deadline_misses == 0U && s_reports[0].meta.skipped_periods == 1U);
    CHECK(s_reports[1].meta.planned_tick == s_reports[0].meta.planned_tick + 200U);

    reset_fakes();
    s_now = UINT32_MAX - 247U;
    run(HW_I2C2_OK, 2U);
    CHECK(s_reports[0].meta.planned_tick > UINT32_MAX - 10U);
    CHECK(s_reports[0].meta.completion_tick < 10U && s_reports[0].meta.response_ticks == 8U);
    CHECK(s_reports[1].meta.planned_tick == s_reports[0].meta.planned_tick + 100U);
    CHECK(s_reports[1].meta.validity.valid && s_reports[1].meta.deadline_misses == 0U);
}

int main(void)
{
    test_ready_and_hysteresis();
    test_failed_initialization();
    test_invalid_measurements();
    test_groups_and_errors();
    test_budget_and_wrap();
    printf("Motion task: %u checks passed\n", s_checks);
    return 0;
}
