#include "coldboot_record.h"

#include <stddef.h>
#include <string.h>

void ColdbootRecord_Init(ColdbootRecord *record)
{
    if (record == NULL) {
        return;
    }
    memset(record, 0, sizeof(*record));
    record->next_sequence = 1U;
}

bool ColdbootRecord_Add(ColdbootRecord *record, uint32_t tick_ms,
                        ColdbootStage stage, ColdbootStatus status,
                        uint32_t detail0, uint32_t detail1, uint32_t detail2)
{
    if (record == NULL) {
        return false;
    }

    uint32_t index;
    if (record->count < COLDBOOT_RECORD_CAPACITY) {
        index = (record->oldest + record->count) % COLDBOOT_RECORD_CAPACITY;
        ++record->count;
    } else {
        index = record->oldest;
        record->oldest = (record->oldest + 1U) % COLDBOOT_RECORD_CAPACITY;
        ++record->overflow_count;
    }

    record->entries[index] = (ColdbootRecordEntry){
        .sequence = record->next_sequence++,
        .tick_ms = tick_ms,
        .stage = stage,
        .status = status,
        .detail0 = detail0,
        .detail1 = detail1,
        .detail2 = detail2
    };
    return true;
}

uint32_t ColdbootRecord_Count(const ColdbootRecord *record)
{
    return record == NULL ? 0U : record->count;
}

bool ColdbootRecord_Get(const ColdbootRecord *record, uint32_t index,
                        ColdbootRecordEntry *entry)
{
    if (record == NULL || entry == NULL || index >= record->count) {
        return false;
    }
    uint32_t physical = (record->oldest + index) % COLDBOOT_RECORD_CAPACITY;
    *entry = record->entries[physical];
    return true;
}

uint32_t ColdbootRecord_OverflowCount(const ColdbootRecord *record)
{
    return record == NULL ? 0U : record->overflow_count;
}
