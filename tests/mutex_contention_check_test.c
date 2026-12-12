#include "mutex_contention_check.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned s_checks;
#define CHECK(condition) do { ++s_checks; assert(condition); } while (0)

typedef struct {
    const uint8_t priority, result, counter_increase, detail;
} TestEvent;

static const TestEvent s_expected[] = {
    {1, I2C2_MUTEX_OK, 1, 0},
    {1, I2C2_MUTEX_ALREADY_OWNED, 0, 0},
    {4, I2C2_MUTEX_OWNER_MISMATCH, 0, 0},
    {4, I2C2_MUTEX_OK, 0, 50},
    {4, I2C2_MUTEX_OK, 0, 3},
    {4, I2C2_MUTEX_OK, 0, 0},
    {4, I2C2_MUTEX_OK, 2, 1},
    {3, I2C2_MUTEX_OK, 0, 0},
    {1, I2C2_MUTEX_OK, 0, 0},
    {4, I2C2_MUTEX_OK, 0, 1},
    {4, I2C2_MUTEX_OK, 0, 0},
    {1, I2C2_MUTEX_OK, 3, 0},
    {4, I2C2_MUTEX_TIMEOUT, 0, 0},
    {4, I2C2_MUTEX_OK, 0, 50},
    {4, I2C2_MUTEX_OK, 0, 1},
    {4, I2C2_MUTEX_TIMEOUT, 0, 50},
    {1, I2C2_MUTEX_OK, 0, 1},
    {1, I2C2_MUTEX_OK, 0, 0},
    {4, I2C2_MUTEX_OK, 4, 0},
    {4, I2C2_MUTEX_OK, 0, 0},
};
_Static_assert(sizeof s_expected / sizeof *s_expected == MD_EVENT_COUNT, "fixture event order");

static void make_round(MutexDiagEvent *events, unsigned round, uint32_t start)
{
    for (unsigned i = 0U; i < MD_EVENT_COUNT; ++i) {
        const TestEvent *e = &s_expected[i];
        events[i] = (MutexDiagEvent){
            .tick = start + i + (i >= MD_B_TIMED_OUT ? 50U : 0U),
            .detail = e->detail,
            .counter = e->counter_increase != 0U ? (uint16_t)((round - 1U) * 4U + e->counter_increase)
                                                : MUTEX_DIAG_NO_COUNTER,
            .kind = (uint8_t)i, .round = (uint8_t)round, .priority = e->priority, .result = e->result
        };
    }
}

static I2c2BusMutexStats stats_for(unsigned round)
{
    return (I2c2BusMutexStats){
        .acquisition_count = 4U * round, .release_count = 4U * round,
        .timeout_count = 2U * round, .recursive_attempt_count = round,
        .owner_mismatch_count = round
    };
}

static bool validate(MutexDiagEvent *events, unsigned count, MutexDiagSummary *summary)
{
    const I2c2BusMutexStats stats = stats_for(1U);
    return MutexDiag_ValidateRound(summary, events, count, 1U, &stats);
}

static void test_pass_and_capacity(void)
{
    MutexDiagTrace trace = {0};
    MutexDiagSummary summary = {0};
    MutexDiagEvent events[MD_EVENT_COUNT];
    CHECK(!MutexDiag_Passed(&summary, &trace));
    for (unsigned round = 1U; round <= MUTEX_DIAG_ROUNDS; ++round) {
        make_round(events, round, UINT32_MAX - 15U);
        if (round == 2U) {
            events[MD_B_TIMED_OUT].detail = 52U;
        }
        for (unsigned i = 0U; i < MD_EVENT_COUNT; ++i) {
            assert(MutexDiag_Record(&trace, &events[i]));
        }
        const I2c2BusMutexStats stats = stats_for(round);
        CHECK(MutexDiag_ValidateRound(&summary, events, MD_EVENT_COUNT, round, &stats));
    }
    CHECK(trace.count == 200U && !trace.overflow);
    CHECK(summary.completed == 10U && summary.handoffs == 10U && summary.retries == 10U);
    CHECK(summary.zero_wait == 10U && summary.timeouts == 10U);
    CHECK(summary.timeout_min == 50U && summary.timeout_max == 52U);
    CHECK(summary.inherited == 10U && summary.restored == 20U);
    CHECK(summary.recursive == 10U && summary.non_owner == 10U);
    CHECK(trace.events[0].round == 1U && trace.events[199].round == 10U);
    CHECK(MutexDiag_Passed(&summary, &trace));
    summary.ownership_errors = 1U;
    CHECK(!MutexDiag_Passed(&summary, &trace));
    summary.ownership_errors = 0U;
    CHECK(!MutexDiag_Record(&trace, &events[0]));
    CHECK(trace.count == 200U && trace.overflow && trace.events[199].kind == MD_B_RETRY_GIVE);
    CHECK(!MutexDiag_Passed(&summary, &trace));
}

static void test_scheduling_order(void)
{
    MutexDiagEvent events[MD_EVENT_COUNT];
    MutexDiagSummary summary = {0};
    make_round(events, 1U, 0U);
    const uint32_t take_tick = events[MD_B_HANDOFF_TAKE].tick;
    const uint32_t witness_tick = events[MD_M_RAN].tick;
    const MutexDiagEvent witness = events[MD_M_RAN];
    events[MD_M_RAN] = events[MD_B_HANDOFF_TAKE];
    events[MD_B_HANDOFF_TAKE] = witness;
    events[MD_B_HANDOFF_TAKE].tick = take_tick;
    events[MD_M_RAN].tick = witness_tick;
    CHECK(validate(events, MD_EVENT_COUNT, &summary));
    CHECK(summary.inherited == 1U && summary.restored == 2U);

    summary = (MutexDiagSummary){0};
    events[MD_A_INHERITED].priority = 1U;
    CHECK(!validate(events, MD_EVENT_COUNT, &summary));
    CHECK(summary.inherited == 0U && summary.completed == 0U && summary.unexpected == 1U);

    summary = (MutexDiagSummary){0};
    make_round(events, 1U, 0U);
    events[MD_A_INHERITED].detail = 1U;
    CHECK(!validate(events, MD_EVENT_COUNT, &summary));
    CHECK(summary.inherited == 0U);
    summary = (MutexDiagSummary){0};
    events[MD_A_INHERITED].detail = 3U;
    events[MD_B_OWNER_AGAIN].detail = 0U;
    CHECK(!validate(events, MD_EVENT_COUNT, &summary));
    CHECK(summary.completed == 0U);
}

static void test_failures(void)
{
    MutexDiagEvent events[MD_EVENT_COUNT];
    MutexDiagSummary summary = {0};
    make_round(events, 1U, 0U);
    events[MD_B_RETRY_TAKE].counter = 2U;
    CHECK(!validate(events, MD_EVENT_COUNT, &summary));
    CHECK(summary.counter_errors == 1U && summary.completed == 0U);

    make_round(events, 1U, 0U);
    summary = (MutexDiagSummary){0};
    CHECK(!validate(events, MD_EVENT_COUNT - 1U, &summary));
    CHECK(summary.handoffs == 1U && summary.retries == 0U);
    CHECK(!validate(events, MD_EVENT_COUNT + 1U, &summary));

    make_round(events, 1U, 0U);
    summary = (MutexDiagSummary){0};
    I2c2BusMutexStats stats = stats_for(1U);
    --stats.release_count;
    CHECK(!MutexDiag_ValidateRound(&summary, events, MD_EVENT_COUNT, 1U, &stats));
    CHECK(summary.unexpected == 1U);
    CHECK(!MutexDiag_ValidateRound(&summary, events, MD_EVENT_COUNT, 2U, &stats));

    summary = (MutexDiagSummary){0};
    events[MD_B_TIMED_OUT].detail = 49U;
    events[MD_B_ZERO].detail = 2U;
    CHECK(!validate(events, MD_EVENT_COUNT, &summary));
    CHECK(summary.timeouts == 0U && summary.zero_wait == 0U);
    summary = (MutexDiagSummary){0};
    events[MD_B_TIMED_OUT].detail = 53U;
    events[MD_B_ZERO].detail = 1U;
    CHECK(!validate(events, MD_EVENT_COUNT, &summary));
    CHECK(summary.timeouts == 0U && summary.zero_wait == 1U);
    summary = (MutexDiagSummary){0};
    events[MD_B_TIMED_OUT].detail = 50U;
    events[MD_B_TIMED_OUT].result = I2C2_MUTEX_OK;
    CHECK(!validate(events, MD_EVENT_COUNT, &summary));
    CHECK(summary.timeouts == 0U);
    summary = (MutexDiagSummary){0};
    make_round(events, 1U, 0U);
    events[MD_B_RETRY_GIVE].tick = 251U;
    CHECK(!validate(events, MD_EVENT_COUNT, &summary));
    CHECK(summary.retries == 0U);
}

static void test_format(void)
{
    char line[256];
    const MutexDiagEvent event = {
        .tick = UINT32_MAX, .detail = UINT32_MAX, .kind = MD_A_TIMEOUT_RESTORED,
        .round = 10U, .counter = MUTEX_DIAG_NO_COUNTER, .priority = 1U, .result = I2C2_MUTEX_OK
    };
    CHECK(MutexDiag_FormatEvent(line, sizeof line, 200U, &event));
    CHECK(strstr(line, "trial=1 rep=10 seq=200 tick=4294967295") != NULL);
    CHECK(strstr(line, "A_TIMEOUT_RESTORED prio=1 result=0 detail=4294967295") != NULL);
    CHECK(strstr(line, "count=65535 expected=65535\r\n") != NULL);
    CHECK(!MutexDiag_FormatEvent(line, 16U, 200U, &event));
    CHECK(!MutexDiag_FormatEvent(line, sizeof line, 0U, &(MutexDiagEvent){.kind = MD_EVENT_COUNT}));
    CHECK(MutexDiag_ExpectedCounter(10U, MD_B_RETRY_TAKE) == 40U);
    CHECK(MutexDiag_ExpectedCounter(0U, MD_A_TAKE) == MUTEX_DIAG_NO_COUNTER);
}

int main(void)
{
    test_pass_and_capacity();
    test_scheduling_order();
    test_failures();
    test_format();
    printf("Mutex contention diagnostic: %u checks passed\n", s_checks);
    return 0;
}
