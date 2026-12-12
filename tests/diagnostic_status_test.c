#include "diagnostic_status.h"

#include <stdio.h>
#include <string.h>

static unsigned int s_check_count;

static int check(int condition, const char *name)
{
    s_check_count++;
    if (!condition) {
        (void)fprintf(stderr, "FAIL: %s\n", name);
        return 1;
    }
    return 0;
}

int main(void)
{
    DiagnosticStatus sample = {
        1234U, 1000U, 1250U, 1000U, 4U, 1U,
        14000U, 13000U, 512U, 1024U, 0U
    };
    DiagnosticStatus maximum = {
        UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX,
        UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX,
        UINT32_MAX, UINT32_MAX, UINT32_MAX
    };
    const char expected[] =
        "rtTick=1234 rtDelta=1000 halTick=1250 halDelta=1000 "
        "a=4 b=1 heapFree=14000B heapMin=13000B "
        "stackA=512B stackB=1024B fault=0\r\n";
    char buffer[DIAGNOSTIC_STATUS_RECORD_CAPACITY];
    char short_buffer[8];
    size_t length = 99U;
    int failures = 0;

    failures += check(DiagnosticStatus_Format(buffer, sizeof(buffer),
                                               &sample, &length),
                      "formats a complete record");
    failures += check(strcmp(buffer, expected) == 0,
                      "formats all integer fields and units");
    failures += check(length == strlen(expected),
                      "reports exact formatted length");

    failures += check(DiagnosticStatus_ElapsedTicks(250U, 125U) == 125U,
                      "computes elapsed ticks without wrap");
    failures += check(DiagnosticStatus_ElapsedTicks(0x00000020U,
                                                    0xFFFFFFF0U) == 48U,
                      "computes elapsed ticks across uint32 wrap");

    failures += check(DiagnosticStatus_Format(buffer, sizeof(buffer),
                                               &maximum, &length),
                      "maximum 32-bit values fit the bounded record");
    failures += check(length < sizeof(buffer),
                      "maximum record remains within capacity");

    memset(short_buffer, 'X', sizeof(short_buffer));
    length = 99U;
    failures += check(!DiagnosticStatus_Format(short_buffer,
                                                sizeof(short_buffer),
                                                &sample, &length),
                      "reports a truncated record");
    failures += check(short_buffer[sizeof(short_buffer) - 1U] == '\0',
                      "truncated record remains terminated");
    failures += check(length == 0U,
                      "truncated output has no accepted length");

    failures += check(!DiagnosticStatus_Format(0, 1U, &sample, &length),
                      "rejects a null output buffer");
    failures += check(!DiagnosticStatus_Format(buffer, sizeof(buffer), 0,
                                                &length),
                      "rejects a null status snapshot");
    failures += check(!DiagnosticStatus_Format(buffer, 0U, &sample, &length),
                      "rejects zero capacity");

    if (failures != 0) {
        return 1;
    }
    (void)printf("diagnostic_status: %u checks passed\n", s_check_count);
    return 0;
}
