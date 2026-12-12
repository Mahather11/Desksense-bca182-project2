#ifndef DESKSENSE_MUTEX_CONTENTION_CHECK_H
#define DESKSENSE_MUTEX_CONTENTION_CHECK_H

#include "i2c2_bus_mutex.h"
#include <stddef.h>

#define MUTEX_DIAG_ROUNDS 10U
#define MUTEX_DIAG_WAIT_TICKS I2C2_MUTEX_ACQUIRE_TIMEOUT_MS
#define MUTEX_DIAG_ZERO_MAX_TICKS 1U
#define MUTEX_DIAG_TIMEOUT_MAX_TICKS (MUTEX_DIAG_WAIT_TICKS + 2U)
#define MUTEX_DIAG_BASE_PRIORITY 1U
#define MUTEX_DIAG_WITNESS_PRIORITY 3U
#define MUTEX_DIAG_HIGH_PRIORITY 4U
#define MUTEX_DIAG_NO_COUNTER UINT16_MAX

typedef enum {
    MD_A_TAKE = 0,
    MD_A_RECURSE,
    MD_B_BAD_GIVE,
    MD_B_HANDOFF_WAIT,
    MD_A_INHERITED,
    MD_A_HANDOFF_EXIT,
    MD_B_HANDOFF_TAKE,
    MD_M_RAN,
    MD_A_RESTORED,
    MD_B_OWNER_AGAIN,
    MD_B_HANDOFF_GIVE,
    MD_A_TIMEOUT_TAKE,
    MD_B_ZERO,
    MD_B_TIMED_WAIT,
    MD_A_TIMEOUT_BLOCKED,
    MD_B_TIMED_OUT,
    MD_A_TIMEOUT_RESTORED,
    MD_A_TIMEOUT_GIVE,
    MD_B_RETRY_TAKE,
    MD_B_RETRY_GIVE,
    MD_EVENT_COUNT
} MutexDiagEventKind;

#define MUTEX_DIAG_TRACE_CAPACITY (MUTEX_DIAG_ROUNDS * MD_EVENT_COUNT)

typedef struct {
    uint32_t tick;
    uint32_t detail;
    uint16_t counter;
    uint8_t round;
    uint8_t kind;
    uint8_t priority;
    uint8_t result;
} MutexDiagEvent;

typedef struct {
    MutexDiagEvent events[MUTEX_DIAG_TRACE_CAPACITY];
    unsigned count;
    bool overflow;
} MutexDiagTrace;

typedef struct {
    unsigned completed;
    unsigned handoffs;
    unsigned zero_wait;
    unsigned timeouts;
    unsigned retries;
    unsigned inherited;
    unsigned restored;
    unsigned recursive;
    unsigned non_owner;
    unsigned ownership_errors;
    unsigned counter_errors;
    unsigned unexpected;
    uint32_t timeout_min;
    uint32_t timeout_max;
} MutexDiagSummary;

bool MutexDiag_Record(MutexDiagTrace *trace, const MutexDiagEvent *event);
unsigned MutexDiag_ExpectedCounter(unsigned round, MutexDiagEventKind kind);
bool MutexDiag_ValidateRound(MutexDiagSummary *summary, const MutexDiagEvent *events,
                              unsigned count, unsigned round,
                              const I2c2BusMutexStats *stats);
bool MutexDiag_Passed(const MutexDiagSummary *summary, const MutexDiagTrace *trace);
bool MutexDiag_FormatEvent(char *record, size_t capacity, unsigned sequence,
                           const MutexDiagEvent *event);

#endif
