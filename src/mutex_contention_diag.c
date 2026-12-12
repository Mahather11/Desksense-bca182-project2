#include "mutex_contention_diag.h"
#include "diagnostic_status.h"
#include "mutex_contention_check.h"
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#define DIAG_WARMUP_TICKS 12000U
#define WORKER_WARMUP_TICKS 11000U
#define ROUND_PERIOD_TICKS 1000U
#define ROUND_WAIT_TICKS 85U
#define START_WAIT_TICKS 2200U
#define STOP_WAIT_TICKS 2500U
#define DIAG_STACK_WORDS 256U
#define EVENTS_PER_HEALTH_REPORT 8U

typedef enum {
    DIAG_OK = 0, DIAG_SETUP, DIAG_NOTIFY, DIAG_OWNERSHIP, DIAG_COUNTER,
    DIAG_RESULT, DIAG_SEQUENCE, DIAG_OVERFLOW, DIAG_CLEANUP
} DiagFailure;

typedef enum {
    START_HANDOFF = 1, START_WITNESS, CHECK_HANDOFF, HANDOFF_DONE,
    START_TIMEOUT, TIMEOUT_DONE, START_RETRY, RETRY_DONE
} DiagMessage;

typedef enum { REGION_FREE, REGION_A, REGION_B } RegionOwner;

static I2c2BusMutex s_test_mutex;
static TaskHandle_t s_owner, s_witness, s_contender;
static MutexDiagTrace s_trace;
static MutexDiagSummary s_summary;
static DiagFailure s_failure;
static RegionOwner s_region;
static unsigned s_counter;
static unsigned s_ownership_errors, s_counter_errors;
static unsigned s_workers_done;
static bool s_reporting, s_trace_suppressed;

static bool check(bool condition, DiagFailure failure)
{
    if (!condition) {
        taskENTER_CRITICAL();
        if (s_failure == DIAG_OK) {
            s_failure = failure;
        }
        if (failure == DIAG_OWNERSHIP) {
            ++s_ownership_errors;
        }
        if (failure == DIAG_COUNTER) {
            ++s_counter_errors;
        }
        taskEXIT_CRITICAL();
    }
    return condition;
}

static bool running(void)
{
    taskENTER_CRITICAL();
    const bool active = s_failure == DIAG_OK;
    taskEXIT_CRITICAL();
    return active;
}

static uint32_t token(unsigned round, DiagMessage message)
{
    return ((uint32_t)round << 8U) | (uint32_t)message;
}

static bool notify(TaskHandle_t task, unsigned round, DiagMessage message)
{
    return running() &&
           check(xTaskNotify(task, token(round, message), eSetValueWithoutOverwrite) == pdPASS,
                 DIAG_NOTIFY);
}

static bool wait_for(unsigned round, DiagMessage message, TickType_t limit)
{
    uint32_t value = 0U;
    return running() &&
           check(xTaskNotifyWait(0U, UINT32_MAX, &value, limit) == pdTRUE &&
                 value == token(round, message), DIAG_NOTIFY) && running();
}

static bool record(unsigned round, MutexDiagEventKind kind, I2c2BusMutexResult result,
                    uint32_t detail, unsigned counter)
{
    const unsigned priority = uxTaskPriorityGet(NULL);
    taskENTER_CRITICAL();
    const MutexDiagEvent event = {
        .tick = xTaskGetTickCount(), .detail = detail, .counter = (uint16_t)counter,
        .round = (uint8_t)round, .kind = (uint8_t)kind,
        .priority = (uint8_t)priority, .result = (uint8_t)result
    };
    const bool recorded = !s_reporting && MutexDiag_Record(&s_trace, &event);
    taskEXIT_CRITICAL();
    return check(recorded, DIAG_OVERFLOW);
}

static bool has_ownership(bool expected)
{
    bool owned = false;
    const I2c2BusMutexResult result = I2c2BusMutex_IsOwnedByCurrentTask(&s_test_mutex, &owned);
    return check(result == I2C2_MUTEX_OK && owned == expected, DIAG_OWNERSHIP);
}

static bool enter_region(unsigned round, MutexDiagEventKind kind, RegionOwner owner,
                          TickType_t wait, bool *taken)
{
    const TickType_t start = xTaskGetTickCount();
    const I2c2BusMutexResult result = I2c2BusMutex_Acquire(&s_test_mutex, wait);
    const uint32_t elapsed = (uint32_t)xTaskGetTickCount() - start;
    unsigned observed = MUTEX_DIAG_NO_COUNTER;
    *taken = result == I2C2_MUTEX_OK;
    bool valid = check(*taken, DIAG_RESULT) && has_ownership(true) && running();
    if (valid) {
        taskENTER_CRITICAL();
        const bool exclusive = s_region == REGION_FREE;
        const bool sequence = s_counter + 1U == MutexDiag_ExpectedCounter(round, kind);
        if (exclusive && sequence) {
            s_region = owner;
            ++s_counter;
        }
        observed = s_counter;
        taskEXIT_CRITICAL();
        valid = check(exclusive, DIAG_OWNERSHIP) && check(sequence, DIAG_COUNTER);
    }
    const uint32_t detail = kind == MD_B_HANDOFF_TAKE || kind == MD_B_RETRY_TAKE ? elapsed : 0U;
    return record(round, kind, result, detail, observed) && valid;
}

static I2c2BusMutexResult give_region(RegionOwner owner, bool *taken)
{
    taskENTER_CRITICAL();
    if (s_region == owner) {
        s_region = REGION_FREE;
    }
    taskEXIT_CRITICAL();
    const I2c2BusMutexResult given = I2c2BusMutex_Release(&s_test_mutex);
    if (given == I2C2_MUTEX_OK) {
        *taken = false;
    }
    check(given == I2C2_MUTEX_OK, DIAG_CLEANUP);
    return given;
}

static bool give_and_record(unsigned round, MutexDiagEventKind kind, RegionOwner owner, bool *taken)
{
    const I2c2BusMutexResult given = give_region(owner, taken);
    return record(round, kind, given, 0U, MUTEX_DIAG_NO_COUNTER) && given == I2C2_MUTEX_OK;
}

static void cleanup(RegionOwner owner, bool taken)
{
    if (taken) {
        (void)give_region(owner, &taken);
    }
}

static bool owner_handoff(unsigned round)
{
    bool taken = false;
    bool ok = enter_region(round, MD_A_TAKE, REGION_A, 0U, &taken);
    if (ok) {
        const I2c2BusMutexResult recursive = I2c2BusMutex_Acquire(&s_test_mutex, 0U);
        ok = record(round, MD_A_RECURSE, recursive, 0U, MUTEX_DIAG_NO_COUNTER) &&
             check(recursive == I2C2_MUTEX_ALREADY_OWNED, DIAG_RESULT) &&
             has_ownership(true) && notify(s_contender, round, START_HANDOFF);
    }
    if (ok) {
        const unsigned state = (eTaskGetState(s_contender) == eBlocked ? 1U : 0U) |
                               (eTaskGetState(s_witness) == eReady ? 2U : 0U);
        ok = record(round, MD_A_INHERITED, I2C2_MUTEX_OK, state, MUTEX_DIAG_NO_COUNTER) &&
             check(state == 3U && uxTaskPriorityGet(NULL) == MUTEX_DIAG_HIGH_PRIORITY,
                   DIAG_SEQUENCE) && has_ownership(true) &&
             record(round, MD_A_HANDOFF_EXIT, I2C2_MUTEX_OK, 0U, MUTEX_DIAG_NO_COUNTER);
    }
    if (ok) {
        /* Keep B's region alive until A has returned from give. This tests
         * that the previous owner cannot erase the new owner's metadata. */
        ok = give_region(REGION_A, &taken) == I2C2_MUTEX_OK &&
             record(round, MD_A_RESTORED, I2C2_MUTEX_OK, 0U, MUTEX_DIAG_NO_COUNTER) &&
             check(uxTaskPriorityGet(NULL) == MUTEX_DIAG_BASE_PRIORITY, DIAG_SEQUENCE) &&
             has_ownership(false) && notify(s_contender, round, CHECK_HANDOFF) &&
             wait_for(round, HANDOFF_DONE, ROUND_WAIT_TICKS);
    }
    cleanup(REGION_A, taken);
    return ok;
}

static bool owner_timeout(unsigned round)
{
    bool taken = false;
    bool ok = enter_region(round, MD_A_TIMEOUT_TAKE, REGION_A, 0U, &taken) &&
              notify(s_contender, round, START_TIMEOUT);
    if (ok) {
        const bool blocked = eTaskGetState(s_contender) == eBlocked;
        ok = record(round, MD_A_TIMEOUT_BLOCKED, I2C2_MUTEX_OK, blocked, MUTEX_DIAG_NO_COUNTER) &&
             check(blocked && uxTaskPriorityGet(NULL) == MUTEX_DIAG_HIGH_PRIORITY,
                   DIAG_SEQUENCE) &&
             /* B can finish this wait only by timing out while A owns the mutex. */
             wait_for(round, TIMEOUT_DONE, ROUND_WAIT_TICKS);
    }
    if (ok) {
        const bool owned = has_ownership(true);
        ok = record(round, MD_A_TIMEOUT_RESTORED, I2C2_MUTEX_OK, owned, MUTEX_DIAG_NO_COUNTER) &&
             owned && check(uxTaskPriorityGet(NULL) == MUTEX_DIAG_BASE_PRIORITY, DIAG_SEQUENCE) &&
             give_and_record(round, MD_A_TIMEOUT_GIVE, REGION_A, &taken) &&
             notify(s_contender, round, START_RETRY) && wait_for(round, RETRY_DONE, ROUND_WAIT_TICKS);
    }
    cleanup(REGION_A, taken);
    return ok;
}

static bool contender_handoff(unsigned round)
{
    const I2c2BusMutexResult bad_give = I2c2BusMutex_Release(&s_test_mutex);
    bool taken = false;
    const bool entered =
        record(round, MD_B_BAD_GIVE, bad_give, 0U, MUTEX_DIAG_NO_COUNTER) &&
        check(bad_give == I2C2_MUTEX_OWNER_MISMATCH, DIAG_RESULT) &&
        notify(s_witness, round, START_WITNESS) &&
        record(round, MD_B_HANDOFF_WAIT, I2C2_MUTEX_OK, MUTEX_DIAG_WAIT_TICKS, MUTEX_DIAG_NO_COUNTER) &&
        enter_region(round, MD_B_HANDOFF_TAKE, REGION_B, MUTEX_DIAG_WAIT_TICKS, &taken);
    bool ok = false;
    if (entered && wait_for(round, CHECK_HANDOFF, ROUND_WAIT_TICKS)) {
        const bool owned = has_ownership(true);
        ok = record(round, MD_B_OWNER_AGAIN, I2C2_MUTEX_OK, owned, MUTEX_DIAG_NO_COUNTER) &&
             owned && give_and_record(round, MD_B_HANDOFF_GIVE, REGION_B, &taken) &&
             notify(s_owner, round, HANDOFF_DONE);
    }
    cleanup(REGION_B, taken);
    return ok;
}

static bool observe_timeout(unsigned round, MutexDiagEventKind kind, TickType_t wait)
{
    const TickType_t start = xTaskGetTickCount();
    const I2c2BusMutexResult result = I2c2BusMutex_Acquire(&s_test_mutex, wait);
    const uint32_t elapsed = (uint32_t)xTaskGetTickCount() - start;
    bool good = record(round, kind, result, elapsed, MUTEX_DIAG_NO_COUNTER) &&
                check(result == I2C2_MUTEX_TIMEOUT, DIAG_RESULT);
    if (result == I2C2_MUTEX_OK) {
        cleanup(REGION_B, true);
    }
    if (good) {
        const uint32_t max_ticks = wait == 0U ? MUTEX_DIAG_ZERO_MAX_TICKS : MUTEX_DIAG_TIMEOUT_MAX_TICKS;
        good = check(elapsed >= wait && elapsed <= max_ticks, DIAG_SEQUENCE) && has_ownership(false);
    }
    return good;
}

static bool contender_timeout(unsigned round)
{
    bool taken = false;
    const bool ok = observe_timeout(round, MD_B_ZERO, 0U) &&
        record(round, MD_B_TIMED_WAIT, I2C2_MUTEX_OK, MUTEX_DIAG_WAIT_TICKS, MUTEX_DIAG_NO_COUNTER) &&
        observe_timeout(round, MD_B_TIMED_OUT, MUTEX_DIAG_WAIT_TICKS) &&
        notify(s_owner, round, TIMEOUT_DONE) && wait_for(round, START_RETRY, ROUND_WAIT_TICKS) &&
        enter_region(round, MD_B_RETRY_TAKE, REGION_B, 0U, &taken) &&
        give_and_record(round, MD_B_RETRY_GIVE, REGION_B, &taken) &&
        notify(s_owner, round, RETRY_DONE);
    cleanup(REGION_B, taken);
    return ok;
}

static void stop_task(void)
{
    /* Terminal state. No task waits here for a diagnostic command or reset. */
    for (;;) {
        vTaskSuspend(NULL);
    }
}

static void finish_worker(void)
{
    taskENTER_CRITICAL();
    ++s_workers_done;
    taskEXIT_CRITICAL();
    stop_task();
}

static void MutexContentionDiag_ContenderTask(void *argument)
{
    (void)argument;
    if (running()) {
        vTaskDelay(WORKER_WARMUP_TICKS);
    }
    for (unsigned round = 1U; round <= MUTEX_DIAG_ROUNDS; ++round) {
        if (!wait_for(round, START_HANDOFF, START_WAIT_TICKS) || !contender_handoff(round) ||
            !wait_for(round, START_TIMEOUT, ROUND_WAIT_TICKS) || !contender_timeout(round)) {
            break;
        }
    }
    finish_worker();
}

static void MutexContentionDiag_WitnessTask(void *argument)
{
    (void)argument;
    if (running()) {
        vTaskDelay(WORKER_WARMUP_TICKS);
    }
    for (unsigned round = 1U; round <= MUTEX_DIAG_ROUNDS; ++round) {
        if (!wait_for(round, START_WITNESS, START_WAIT_TICKS) ||
            !record(round, MD_M_RAN, I2C2_MUTEX_OK, 0U, MUTEX_DIAG_NO_COUNTER)) {
            break;
        }
        /* Runnable at priority 3 before A inherits. Keep its work finite
         * even if priority inheritance is broken. */
        volatile unsigned work = 0U;
        for (unsigned i = 0U; i < 128U; ++i) {
            work += i;
        }
    }
    finish_worker();
}

static void finish_owner(void)
{
    const TickType_t start = xTaskGetTickCount();
    bool stopped;
    do {
        taskENTER_CRITICAL();
        stopped = s_workers_done == 2U;
        taskEXIT_CRITICAL();
        if (stopped) {
            break;
        }
        vTaskDelay(1U);
    } while ((uint32_t)(xTaskGetTickCount() - start) < STOP_WAIT_TICKS);
    check(stopped, DIAG_CLEANUP);

    taskENTER_CRITICAL();
    /* A terminate-on-error path still publishes a verdict. Only emit the
     * trace when the workers stopped and all test ownership was cleared. */
    s_trace_suppressed = !stopped || s_test_mutex.acquired || s_region != REGION_FREE;
    s_summary.ownership_errors += s_ownership_errors;
    s_summary.counter_errors += s_counter_errors;
    s_reporting = true;
    taskEXIT_CRITICAL();
    stop_task();
}

static void MutexContentionDiag_OwnerTask(void *argument)
{
    (void)argument;
    if (!running()) {
        stop_task();
    }
    TickType_t anchor = xTaskGetTickCount();
    vTaskDelayUntil(&anchor, DIAG_WARMUP_TICKS);
    for (unsigned round = 1U; round <= MUTEX_DIAG_ROUNDS && running(); ++round) {
        const unsigned offset = s_trace.count;
        const bool ran = owner_handoff(round) && owner_timeout(round);
        I2c2BusMutexStats stats;
        const I2c2BusMutexResult result = I2c2BusMutex_GetStats(&s_test_mutex, &stats);
        /* Peer workers are blocked until the next tagged command, except on
         * failure where they can finish the current bounded operation. */
        if (!ran) {
            break;
        }
        if (!check(MutexDiag_ValidateRound(&s_summary, &s_trace.events[offset],
                                           s_trace.count - offset, round,
                                           result == I2C2_MUTEX_OK ? &stats : NULL),
                   DIAG_SEQUENCE)) {
            break;
        }
        if (round < MUTEX_DIAG_ROUNDS) {
            vTaskDelayUntil(&anchor, ROUND_PERIOD_TICKS);
        }
    }
    finish_owner();
}

void MutexContentionDiag_Start(void)
{
    if (!check(I2c2BusMutex_Create(&s_test_mutex) == I2C2_MUTEX_OK &&
               xTaskCreate(MutexContentionDiag_OwnerTask, "mutex-owner", DIAG_STACK_WORDS,
                           NULL, MUTEX_DIAG_BASE_PRIORITY, &s_owner) == pdPASS &&
               xTaskCreate(MutexContentionDiag_WitnessTask, "mutex-witness", DIAG_STACK_WORDS,
                           NULL, MUTEX_DIAG_WITNESS_PRIORITY, &s_witness) == pdPASS &&
               xTaskCreate(MutexContentionDiag_ContenderTask, "mutex-high", DIAG_STACK_WORDS,
                           NULL, MUTEX_DIAG_HIGH_PRIORITY, &s_contender) == pdPASS, DIAG_SETUP)) {
        s_reporting = true;
    }
}

static bool send_summary(bool (*send)(const uint8_t *, uint16_t), unsigned part)
{
    char line[DIAGNOSTIC_STATUS_RECORD_CAPACITY];
    int n;
    if (part == 0U) {
        n = snprintf(line, sizeof line,
            "mutex_counts trial=1 expected=%u complete=%u handoff=%u zero=%u timeout=%u "
            "timeout_min=%lu timeout_max=%lu retry=%u inherit=%u restore=%u recursive=%u bad_give=%u\r\n",
            MUTEX_DIAG_ROUNDS, s_summary.completed, s_summary.handoffs, s_summary.zero_wait,
            s_summary.timeouts, (unsigned long)s_summary.timeout_min, (unsigned long)s_summary.timeout_max,
            s_summary.retries, s_summary.inherited, s_summary.restored, s_summary.recursive,
            s_summary.non_owner);
    } else {
        const bool pass = s_failure == DIAG_OK && !s_trace_suppressed &&
                          MutexDiag_Passed(&s_summary, &s_trace);
        n = snprintf(line, sizeof line,
            "mutex_result trial=1 verdict=%s reason=%u ownership_errors=%u counter_errors=%u "
            "unexpected=%u trace=%u overflow=%u suppressed=%u\r\n",
            pass ? "PASS" : "FAIL", (unsigned)s_failure, s_summary.ownership_errors,
            s_summary.counter_errors, s_summary.unexpected + (unsigned)(s_failure != DIAG_OK),
            s_trace.count, (unsigned)s_trace.overflow, (unsigned)s_trace_suppressed);
    }
    return n >= 0 && (size_t)n < sizeof line && send((const uint8_t *)line, (uint16_t)n);
}

bool MutexContentionDiag_Report(bool (*send)(const uint8_t *, uint16_t))
{
    static bool banner_sent;
    static unsigned next_event, next_summary;
    if (!banner_sent) {
        static const char banner[] =
            "mutex_start profile=desksense_step2_mutex_contention trial=1 reps=10 warmup_ticks=12000\r\n";
        if (!send((const uint8_t *)banner, (uint16_t)(sizeof banner - 1U))) {
            return false;
        }
        banner_sent = true;
    }

    taskENTER_CRITICAL();
    const bool ready = s_reporting;
    taskEXIT_CRITICAL();
    if (!ready || next_summary == 2U) {
        return true;
    }

    const unsigned available = s_trace_suppressed ? 0U : s_trace.count;
    for (unsigned sent = 0U; sent < EVENTS_PER_HEALTH_REPORT && next_event < available; ++sent) {
        char line[DIAGNOSTIC_STATUS_RECORD_CAPACITY];
        if (!MutexDiag_FormatEvent(line, sizeof line, next_event + 1U, &s_trace.events[next_event]) ||
            !send((const uint8_t *)line, (uint16_t)strlen(line))) {
            return false;
        }
        ++next_event;
    }
    if (next_event == available && next_summary < 2U) {
        if (!send_summary(send, next_summary)) {
            return false;
        }
        ++next_summary;
    }
    return true;
}
