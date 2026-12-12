#ifndef DESKSENSE_DIAGNOSTIC_STATUS_H
#define DESKSENSE_DIAGNOSTIC_STATUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DIAGNOSTIC_STATUS_RECORD_CAPACITY 256U

typedef struct {
    uint32_t rtos_tick;
    uint32_t rtos_tick_delta;
    uint32_t hal_tick;
    uint32_t hal_tick_delta;
    uint32_t task_a_count;
    uint32_t task_b_count;
    uint32_t freertos_free_heap_bytes;
    uint32_t freertos_min_heap_bytes;
    uint32_t task_a_stack_high_water_bytes;
    uint32_t task_b_stack_high_water_bytes;
    uint32_t fault_code;
} DiagnosticStatus;

bool DiagnosticStatus_Format(char *buffer,
                             size_t capacity,
                             const DiagnosticStatus *status,
                             size_t *formatted_length);
uint32_t DiagnosticStatus_ElapsedTicks(uint32_t current,
                                       uint32_t previous);

#endif
