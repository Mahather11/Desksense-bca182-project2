#ifndef DESKSENSE_SYSTEM_CLOCK_H
#define DESKSENSE_SYSTEM_CLOCK_H

#include <stdint.h>

typedef enum {
    DESKSENSE_CLOCK_OK = 0,
    DESKSENSE_CLOCK_HSE_FAILED,
    DESKSENSE_CLOCK_FALLBACK_FAILED
} SystemClockStatus;

SystemClockStatus SystemClock_Config(void);

#endif
