#include "coldboot_record.h"

#include <stdio.h>
#include <stdlib.h>

static unsigned checks;

#define CHECK(expr) do { \
    ++checks; \
    if (!(expr)) { \
        fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static void successful_and_failed_startup(void)
{
    ColdbootRecord record;
    ColdbootRecord_Init(&record);

    CHECK(ColdbootRecord_Add(&record, 12U, COLDBOOT_RESET_CAUSE,
                             COLDBOOT_STATUS_OK, 0x04U, 0U, 0U));
    CHECK(ColdbootRecord_Add(&record, 20U, COLDBOOT_I2C_INIT,
                             COLDBOOT_STATUS_OK, 42U, 0U, 0U));
    CHECK(ColdbootRecord_Add(&record, 21U, COLDBOOT_I2C_IDLE,
                             COLDBOOT_STATUS_OK, 1U, 1U, 0U));
    CHECK(ColdbootRecord_Add(&record, 22U, COLDBOOT_ADDRESS_PROBE,
                             COLDBOOT_STATUS_OK, 0x68U, 1U, 0U));
    CHECK(ColdbootRecord_Add(&record, 23U, COLDBOOT_WHO_AM_I,
                             COLDBOOT_STATUS_OK, 0xAFU, 0xAFU, 0U));
    CHECK(ColdbootRecord_Add(&record, 24U, COLDBOOT_ID_CHECK,
                             COLDBOOT_STATUS_OK, 0xAFU, 0U, 0U));
    CHECK(ColdbootRecord_Add(&record, 25U, COLDBOOT_SENSOR_INIT,
                             COLDBOOT_STATUS_OK, 2U, 250U, 0U));

    CHECK(ColdbootRecord_Count(&record) == 7U);
    ColdbootRecordEntry entry;
    CHECK(ColdbootRecord_Get(&record, 0U, &entry));
    CHECK(entry.sequence == 1U && entry.tick_ms == 12U);
    CHECK(entry.stage == COLDBOOT_RESET_CAUSE);
    CHECK(ColdbootRecord_Get(&record, 6U, &entry));
    CHECK(entry.sequence == 7U && entry.stage == COLDBOOT_SENSOR_INIT);
    CHECK(entry.status == COLDBOOT_STATUS_OK);

    CHECK(ColdbootRecord_Add(&record, 26U, COLDBOOT_SENSOR_INIT,
                             COLDBOOT_STATUS_FAIL, 5U, 7U, 9U));
    CHECK(ColdbootRecord_Get(&record, 7U, &entry));
    CHECK(entry.status == COLDBOOT_STATUS_FAIL);
    CHECK(entry.detail0 == 5U && entry.detail1 == 7U);

    ColdbootRecord_Init(&record);
    CHECK(ColdbootRecord_Count(&record) == 0U);
    CHECK(ColdbootRecord_OverflowCount(&record) == 0U);
}

static void ordering_and_capacity(void)
{
    ColdbootRecord record;
    ColdbootRecord_Init(&record);

    for (uint32_t i = 0U; i < COLDBOOT_RECORD_CAPACITY + 5U; ++i) {
        CHECK(ColdbootRecord_Add(&record, i * 10U, COLDBOOT_RESET_CAUSE,
                                 i == 0U ? COLDBOOT_STATUS_OK : COLDBOOT_STATUS_NA,
                                 i, 0U, 0U));
    }

    CHECK(ColdbootRecord_Count(&record) == COLDBOOT_RECORD_CAPACITY);
    CHECK(ColdbootRecord_OverflowCount(&record) == 5U);
    ColdbootRecordEntry entry;
    CHECK(ColdbootRecord_Get(&record, 0U, &entry));
    CHECK(entry.sequence == 6U && entry.tick_ms == 50U);
    CHECK(ColdbootRecord_Get(&record, COLDBOOT_RECORD_CAPACITY - 1U, &entry));
    CHECK(entry.sequence == 37U && entry.tick_ms == 360U);
    CHECK(!ColdbootRecord_Get(&record, COLDBOOT_RECORD_CAPACITY, &entry));
    CHECK(!ColdbootRecord_Get(&record, 0U, NULL));
}

static void reset_and_retrieval(void)
{
    ColdbootRecord record;
    ColdbootRecordEntry entry;
    ColdbootRecord_Init(&record);

    CHECK(ColdbootRecord_Add(&record, 1U, COLDBOOT_RESET_CAUSE,
                             COLDBOOT_STATUS_OK, 0x8FU, 0U, 0U));
    CHECK(ColdbootRecord_Add(&record, 2U, COLDBOOT_I2C_RECOVERY,
                             COLDBOOT_STATUS_OK, 3U, 1U, 1U));
    CHECK(ColdbootRecord_Count(&record) == 2U);
    CHECK(ColdbootRecord_Get(&record, 0U, &entry));
    CHECK(entry.detail0 == 0x8FU);
    CHECK(ColdbootRecord_Get(&record, 1U, &entry));
    CHECK(entry.stage == COLDBOOT_I2C_RECOVERY);
    CHECK(entry.detail0 == 3U && entry.detail1 == 1U);

    ColdbootRecord stale;
    ColdbootRecord_Init(&stale);
    CHECK(ColdbootRecord_Count(&stale) == 0U);
    CHECK(!ColdbootRecord_Get(&stale, 0U, &entry));
}

int main(void)
{
    successful_and_failed_startup();
    ordering_and_capacity();
    reset_and_retrieval();
    printf("Coldboot record: %u checks passed\n", checks);
    return EXIT_SUCCESS;
}
