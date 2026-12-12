#ifndef DESKSENSE_MUTEX_CONTENTION_DIAG_H
#define DESKSENSE_MUTEX_CONTENTION_DIAG_H

#include <stdbool.h>
#include <stdint.h>

/* Call once before starting the scheduler. */
void MutexContentionDiag_Start(void);

/* Call only from the integrated health task. A failed send leaves its
 * position unchanged so the next health cycle can retry that record. */
bool MutexContentionDiag_Report(bool (*send)(const uint8_t *data, uint16_t length));

#endif
