#include "diagnostic_status.h"

#include <stdio.h>

uint32_t DiagnosticStatus_ElapsedTicks(uint32_t current,
                                       uint32_t previous)
{
    /* Unsigned subtraction is defined modulo 2^32, including tick wrap. */
    return (uint32_t)(current - previous);
}

bool DiagnosticStatus_Format(char *buffer,
                             size_t capacity,
                             const DiagnosticStatus *status,
                             size_t *formatted_length)
{
    int result;

    if (formatted_length != 0) {
        *formatted_length = 0U;
    }
    if ((buffer == 0) || (capacity == 0U) || (status == 0)) {
        return false;
    }

    buffer[0] = '\0';
    result = snprintf(
        buffer,
        capacity,
        "rtTick=%lu rtDelta=%lu halTick=%lu halDelta=%lu "
        "a=%lu b=%lu heapFree=%luB heapMin=%luB "
        "stackA=%luB stackB=%luB fault=%lu\r\n",
        (unsigned long)status->rtos_tick,
        (unsigned long)status->rtos_tick_delta,
        (unsigned long)status->hal_tick,
        (unsigned long)status->hal_tick_delta,
        (unsigned long)status->task_a_count,
        (unsigned long)status->task_b_count,
        (unsigned long)status->freertos_free_heap_bytes,
        (unsigned long)status->freertos_min_heap_bytes,
        (unsigned long)status->task_a_stack_high_water_bytes,
        (unsigned long)status->task_b_stack_high_water_bytes,
        (unsigned long)status->fault_code);

    if ((result < 0) || ((size_t)result >= capacity)) {
        buffer[capacity - 1U] = '\0';
        return false;
    }

    if (formatted_length != 0) {
        *formatted_length = (size_t)result;
    }
    return true;
}
