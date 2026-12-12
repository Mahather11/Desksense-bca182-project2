#ifndef DESKSENSE_COLDBOOT_RECORD_H
#define DESKSENSE_COLDBOOT_RECORD_H

#include <stdbool.h>
#include <stdint.h>

#define COLDBOOT_RECORD_CAPACITY 32U

typedef enum {
    COLDBOOT_RESET_CAUSE = 1,
    COLDBOOT_I2C_INIT,
    COLDBOOT_I2C_IDLE,
    COLDBOOT_I2C_RECOVERY,
    COLDBOOT_ADDRESS_PROBE,
    COLDBOOT_WHO_AM_I,
    COLDBOOT_ID_CHECK,
    COLDBOOT_SENSOR_INIT,
    COLDBOOT_SENSOR_READY,
    COLDBOOT_RECORD_OVERFLOW
} ColdbootStage;

typedef enum {
    COLDBOOT_STATUS_OK = 0,
    COLDBOOT_STATUS_FAIL,
    COLDBOOT_STATUS_NA
} ColdbootStatus;

typedef struct {
    uint32_t sequence;
    uint32_t tick_ms;
    ColdbootStage stage;
    ColdbootStatus status;
    uint32_t detail0;
    uint32_t detail1;
    uint32_t detail2;
} ColdbootRecordEntry;

typedef struct {
    ColdbootRecordEntry entries[COLDBOOT_RECORD_CAPACITY];
    uint32_t count;
    uint32_t oldest;
    uint32_t overflow_count;
    uint32_t next_sequence;
} ColdbootRecord;

void ColdbootRecord_Init(ColdbootRecord *record);
bool ColdbootRecord_Add(ColdbootRecord *record, uint32_t tick_ms,
                        ColdbootStage stage, ColdbootStatus status,
                        uint32_t detail0, uint32_t detail1, uint32_t detail2);
uint32_t ColdbootRecord_Count(const ColdbootRecord *record);
bool ColdbootRecord_Get(const ColdbootRecord *record, uint32_t index,
                        ColdbootRecordEntry *entry);
uint32_t ColdbootRecord_OverflowCount(const ColdbootRecord *record);

#endif
