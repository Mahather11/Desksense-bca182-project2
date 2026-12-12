#include "mutex_contention_check.h"
#include <stdio.h>

typedef struct {
    const char *name;
    uint8_t priority;
    uint8_t result;
    uint8_t counter_offset;
    uint8_t detail_min;
    uint8_t detail_max;
} EventRule;

static const EventRule s_rules[MD_EVENT_COUNT] = {
    [MD_A_TAKE]             = {"A_TAKE",             1, I2C2_MUTEX_OK,             1, 0, 0},
    [MD_A_RECURSE]          = {"A_RECURSE",          1, I2C2_MUTEX_ALREADY_OWNED,  0, 0, 0},
    [MD_B_BAD_GIVE]         = {"B_BAD_GIVE",         4, I2C2_MUTEX_OWNER_MISMATCH, 0, 0, 0},
    [MD_B_HANDOFF_WAIT]     = {"B_HANDOFF_WAIT",     4, I2C2_MUTEX_OK,             0, 50, 50},
    [MD_A_INHERITED]        = {"A_INHERITED",        4, I2C2_MUTEX_OK,             0, 3, 3},
    [MD_A_HANDOFF_EXIT]     = {"A_HANDOFF_EXIT",     4, I2C2_MUTEX_OK,             0, 0, 0},
    [MD_B_HANDOFF_TAKE]     = {"B_HANDOFF_TAKE",     4, I2C2_MUTEX_OK,             2, 0, MUTEX_DIAG_WAIT_TICKS},
    [MD_M_RAN]              = {"M_RAN",              3, I2C2_MUTEX_OK,             0, 0, 0},
    [MD_A_RESTORED]         = {"A_RESTORED",         1, I2C2_MUTEX_OK,             0, 0, 0},
    [MD_B_OWNER_AGAIN]      = {"B_OWNER_AGAIN",      4, I2C2_MUTEX_OK,             0, 1, 1},
    [MD_B_HANDOFF_GIVE]     = {"B_HANDOFF_GIVE",     4, I2C2_MUTEX_OK,             0, 0, 0},
    [MD_A_TIMEOUT_TAKE]    = {"A_TIMEOUT_TAKE",     1, I2C2_MUTEX_OK,             3, 0, 0},
    [MD_B_ZERO]            = {"B_ZERO",             4, I2C2_MUTEX_TIMEOUT,        0, 0, MUTEX_DIAG_ZERO_MAX_TICKS},
    [MD_B_TIMED_WAIT]       = {"B_TIMED_WAIT",       4, I2C2_MUTEX_OK,             0, 50, 50},
    [MD_A_TIMEOUT_BLOCKED]  = {"A_TIMEOUT_BLOCKED",  4, I2C2_MUTEX_OK,             0, 1, 1},
    [MD_B_TIMED_OUT]        = {"B_TIMED_OUT",        4, I2C2_MUTEX_TIMEOUT,        0,
                               MUTEX_DIAG_WAIT_TICKS, MUTEX_DIAG_TIMEOUT_MAX_TICKS},
    [MD_A_TIMEOUT_RESTORED] = {"A_TIMEOUT_RESTORED", 1, I2C2_MUTEX_OK,             0, 1, 1},
    [MD_A_TIMEOUT_GIVE]    = {"A_TIMEOUT_GIVE",     1, I2C2_MUTEX_OK,             0, 0, 0},
    [MD_B_RETRY_TAKE]      = {"B_RETRY_TAKE",       4, I2C2_MUTEX_OK,             4, 0, MUTEX_DIAG_ZERO_MAX_TICKS},
    [MD_B_RETRY_GIVE]      = {"B_RETRY_GIVE",       4, I2C2_MUTEX_OK,             0, 0, 0},
};

bool MutexDiag_Record(MutexDiagTrace *trace, const MutexDiagEvent *event)
{
    if (trace->count >= MUTEX_DIAG_TRACE_CAPACITY) {
        trace->overflow = true;
        return false;
    }
    trace->events[trace->count++] = *event;
    return true;
}

unsigned MutexDiag_ExpectedCounter(unsigned round, MutexDiagEventKind kind)
{
    if (round == 0U || round > MUTEX_DIAG_ROUNDS || (unsigned)kind >= MD_EVENT_COUNT ||
        s_rules[kind].counter_offset == 0U) {
        return MUTEX_DIAG_NO_COUNTER;
    }
    return (round - 1U) * 4U + s_rules[kind].counter_offset;
}

static void count_observation(MutexDiagSummary *summary, const MutexDiagEvent *event)
{
    switch ((MutexDiagEventKind)event->kind) {
    case MD_A_RECURSE: ++summary->recursive; break;
    case MD_B_BAD_GIVE: ++summary->non_owner; break;
    case MD_A_INHERITED: ++summary->inherited; break;
    case MD_A_RESTORED:
    case MD_A_TIMEOUT_RESTORED: ++summary->restored; break;
    case MD_B_HANDOFF_GIVE: ++summary->handoffs; break;
    case MD_B_ZERO: ++summary->zero_wait; break;
    case MD_B_TIMED_OUT:
        if (summary->timeouts == 0U || event->detail < summary->timeout_min) {
            summary->timeout_min = event->detail;
        }
        if (event->detail > summary->timeout_max) {
            summary->timeout_max = event->detail;
        }
        ++summary->timeouts;
        break;
    case MD_B_RETRY_GIVE: ++summary->retries; break;
    default: break;
    }
}

bool MutexDiag_ValidateRound(MutexDiagSummary *summary, const MutexDiagEvent *events,
                              unsigned count, unsigned round,
                              const I2c2BusMutexStats *stats)
{
    if (round != summary->completed + 1U || round > MUTEX_DIAG_ROUNDS ||
        count > MD_EVENT_COUNT) {
        ++summary->unexpected;
        return false;
    }

    /* Either of these ready tasks may be observed first after A leaves.
     * Both must be observed before A confirms its restored priority. */
    const bool witness_first = count > MD_B_HANDOFF_TAKE &&
                               events[MD_B_HANDOFF_TAKE].kind == MD_M_RAN;
    bool valid = true;
    for (unsigned i = 0U; i < count; ++i) {
        const MutexDiagEvent *event = &events[i];
        unsigned expected = i;
        if (witness_first && (i == MD_M_RAN || i == MD_B_HANDOFF_TAKE)) {
            expected = (i == MD_M_RAN) ? MD_B_HANDOFF_TAKE : MD_M_RAN;
        }
        const EventRule *rule = &s_rules[expected];
        if (event->round != round || event->kind != expected ||
            event->priority != rule->priority || event->result != rule->result ||
            event->detail < rule->detail_min || event->detail > rule->detail_max ||
            (uint32_t)(event->tick - events[0].tick) > 250U ||
            (i > 0U && (uint32_t)(event->tick - events[i - 1U].tick) > 250U)) {
            ++summary->unexpected;
            valid = false;
        } else if (event->counter != MutexDiag_ExpectedCounter(round, (MutexDiagEventKind)expected)) {
            ++summary->counter_errors;
            valid = false;
        } else {
            count_observation(summary, event);
        }
    }

    if (count != MD_EVENT_COUNT || stats == NULL ||
        stats->acquisition_count != 4U * round || stats->release_count != 4U * round ||
        stats->timeout_count != 2U * round || stats->owner_mismatch_count != round ||
        stats->recursive_attempt_count != round) {
        ++summary->unexpected;
        valid = false;
    }
    if (valid) {
        ++summary->completed;
    }
    return valid;
}

bool MutexDiag_Passed(const MutexDiagSummary *summary, const MutexDiagTrace *trace)
{
    return !trace->overflow && trace->count == MUTEX_DIAG_TRACE_CAPACITY &&
           summary->completed == MUTEX_DIAG_ROUNDS && summary->handoffs == MUTEX_DIAG_ROUNDS &&
           summary->zero_wait == MUTEX_DIAG_ROUNDS && summary->timeouts == MUTEX_DIAG_ROUNDS &&
           summary->retries == MUTEX_DIAG_ROUNDS && summary->inherited == MUTEX_DIAG_ROUNDS &&
           summary->restored == 2U * MUTEX_DIAG_ROUNDS && summary->recursive == MUTEX_DIAG_ROUNDS &&
           summary->non_owner == MUTEX_DIAG_ROUNDS && summary->ownership_errors == 0U &&
           summary->counter_errors == 0U && summary->unexpected == 0U;
}

bool MutexDiag_FormatEvent(char *record, size_t capacity, unsigned sequence,
                           const MutexDiagEvent *event)
{
    if (event->kind >= MD_EVENT_COUNT) {
        return false;
    }
    const int length = snprintf(
        record, capacity,
        "mutex_diag trial=1 rep=%u seq=%u tick=%lu event=%s prio=%u result=%u "
        "detail=%lu count=%u expected=%u\r\n",
        (unsigned)event->round, sequence, (unsigned long)event->tick,
        s_rules[event->kind].name, (unsigned)event->priority, (unsigned)event->result,
        (unsigned long)event->detail, (unsigned)event->counter,
        MutexDiag_ExpectedCounter(event->round, (MutexDiagEventKind)event->kind));
    return length >= 0 && (size_t)length < capacity;
}
