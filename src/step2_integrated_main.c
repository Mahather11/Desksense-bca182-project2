#if defined(DESKSENSE_STEP2_INTEGRATED_BUILD)

#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>

#include "stm32f4xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"

#include "board_led.h"
#include "diagnostic_status.h"
#include "diagnostic_uart.h"
#include "system_clock.h"
#include "i2c2_bus_mutex.h"
#include "sensor_snapshot_ipc.h"

enum {
    INTEGRATED_FAULT_NONE = 0U,
    INTEGRATED_FAULT_HAL_INIT = 1U,
    INTEGRATED_FAULT_SYSTEM_CLOCK = 2U,
    INTEGRATED_FAULT_HAL_TIMEBASE = 3U,
    INTEGRATED_FAULT_UART_INIT = 4U,
    INTEGRATED_FAULT_UART_TX = 5U,
    INTEGRATED_FAULT_TASK_CREATE = 6U,
    INTEGRATED_FAULT_SCHEDULER_RETURNED = 7U,
    INTEGRATED_FAULT_MALLOC = 8U,
    INTEGRATED_FAULT_STACK_OVERFLOW = 9U,
    INTEGRATED_FAULT_ASSERT = 10U,
    INTEGRATED_FAULT_FORMAT = 11U,
    INTEGRATED_FAULT_I2C2_MUTEX_CREATE = 12U,
    INTEGRATED_FAULT_SNAPSHOT_CREATE = 13U
};

#define INTEGRATED_FOUNDATION_TASK_STACK 768U
#define INTEGRATED_HEALTH_LINE_CAPACITY 256U
#define INTEGRATED_HEALTH_PERIOD_MS 1000U

static TaskHandle_t s_integrated_health_task;
static volatile uint32_t s_fault_code;
static volatile uint32_t s_fault_line;
static volatile uint32_t s_foundation_task_count;
static volatile const char *s_fault_task_name;
static I2c2BusMutex s_i2c2_bus_mutex;
static bool s_creating_snapshot_queues;

static void Integrated_Fail(uint32_t fault_code)
{
    __disable_irq();
    s_fault_code = fault_code;
    if (BoardLed_IsInitialized()) {
        BoardLed_ShowFatalFault();
    }
    for (;;) {
        __NOP();
    }
}

void DeskSense_AssertFailed(uint32_t line)
{
    s_fault_line = line;
    Integrated_Fail(INTEGRATED_FAULT_ASSERT);
}

static bool Integrated_Report(const char *format, ...)
{
    char line[DIAGNOSTIC_STATUS_RECORD_CAPACITY];
    va_list args;
    int length;

    va_start(args, format);
    length = vsnprintf(line, sizeof line, format, args);
    va_end(args);

    if (length < 0 || (size_t)length >= sizeof line) {
        return false;
    }
    return DiagnosticUart_Transmit((const uint8_t *)line,
                                   (uint16_t)length) == HAL_OK;
}

static void Integrated_HealthTask(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    uint32_t previous_rtos_tick = (uint32_t)last_wake;
    uint32_t previous_hal_tick = HAL_GetTick();
    (void)argument;

    for (;;) {
        DiagnosticStatus status;
        char record[DIAGNOSTIC_STATUS_RECORD_CAPACITY];
        size_t record_length = 0U;
        uint32_t rtos_tick;
        uint32_t hal_tick;
        UBaseType_t stack_high_words;

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(INTEGRATED_HEALTH_PERIOD_MS));
        ++s_foundation_task_count;

        rtos_tick = (uint32_t)xTaskGetTickCount();
        hal_tick = HAL_GetTick();
        stack_high_words =
            uxTaskGetStackHighWaterMark(s_integrated_health_task);

        status.rtos_tick = rtos_tick;
        status.rtos_tick_delta =
            DiagnosticStatus_ElapsedTicks(rtos_tick, previous_rtos_tick);
        status.hal_tick = hal_tick;
        status.hal_tick_delta =
            DiagnosticStatus_ElapsedTicks(hal_tick, previous_hal_tick);
        status.task_a_count = s_foundation_task_count;
        status.task_b_count = 0U;
        status.freertos_free_heap_bytes =
            (uint32_t)xPortGetFreeHeapSize();
        status.freertos_min_heap_bytes =
            (uint32_t)xPortGetMinimumEverFreeHeapSize();
        status.task_a_stack_high_water_bytes =
            (uint32_t)stack_high_words * (uint32_t)sizeof(StackType_t);
        status.task_b_stack_high_water_bytes = 0U;
        status.fault_code = s_fault_code;

        previous_rtos_tick = rtos_tick;
        previous_hal_tick = hal_tick;

        if (!DiagnosticStatus_Format(record, sizeof(record), &status,
                                     &record_length)) {
            Integrated_Fail(INTEGRATED_FAULT_FORMAT);
        }

        if (DiagnosticUart_Transmit((const uint8_t *)record,
                                    (uint16_t)record_length) != HAL_OK) {
            Integrated_Fail(INTEGRATED_FAULT_UART_TX);
        }
    }
}

void vApplicationMallocFailedHook(void)
{
    /* Let snapshot Init delete earlier queues before main fails startup. */
    if (!s_creating_snapshot_queues) {
        Integrated_Fail(INTEGRATED_FAULT_MALLOC);
    }
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *task_name)
{
    (void)task;
    s_fault_task_name = task_name;
    Integrated_Fail(INTEGRATED_FAULT_STACK_OVERFLOW);
}

int main(void)
{
    SystemClockStatus clock_status;
    BaseType_t task_result;

    s_fault_code = INTEGRATED_FAULT_NONE;

    if (HAL_Init() != HAL_OK) {
        Integrated_Fail(INTEGRATED_FAULT_HAL_INIT);
    }

    BoardLed_Init();

    clock_status = SystemClock_Config();
    if (clock_status != DESKSENSE_CLOCK_OK) {
        Integrated_Fail(INTEGRATED_FAULT_SYSTEM_CLOCK);
    }

    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    if (HAL_InitTick(TICK_INT_PRIORITY) != HAL_OK) {
        Integrated_Fail(INTEGRATED_FAULT_HAL_TIMEBASE);
    }

    if (DiagnosticUart_Init() != HAL_OK) {
        Integrated_Fail(INTEGRATED_FAULT_UART_INIT);
    }

    if (!Integrated_Report(
            "DeskSense PHASE2-6B INTEGRATED FOUNDATION "
            "MCU=STM32F407ZGT6 HAL=0x%08lX FreeRTOS=%s "
            "HEAP=32768B MODE=FOUNDATION_ONLY\r\n",
            (unsigned long)HAL_GetHalVersion(),
            tskKERNEL_VERSION_NUMBER)) {
        Integrated_Fail(INTEGRATED_FAULT_UART_TX);
    }

    if (I2c2BusMutex_Create(&s_i2c2_bus_mutex) != I2C2_MUTEX_OK) {
        Integrated_Fail(INTEGRATED_FAULT_I2C2_MUTEX_CREATE);
    }

    s_creating_snapshot_queues = true;
    const SnapshotIpcResult snapshots = SensorSnapshotIpc_Init();
    s_creating_snapshot_queues = false;
    if (snapshots != SNAPSHOT_IPC_OK) {
        Integrated_Fail(INTEGRATED_FAULT_SNAPSHOT_CREATE);
    }

    task_result = xTaskCreate(
        Integrated_HealthTask,
        "integrated-health",
        INTEGRATED_FOUNDATION_TASK_STACK,
        NULL,
        tskIDLE_PRIORITY + 1U,
        &s_integrated_health_task);

    if (task_result != pdPASS) {
        Integrated_Fail(INTEGRATED_FAULT_TASK_CREATE);
    }

    vTaskStartScheduler();
    Integrated_Fail(INTEGRATED_FAULT_SCHEDULER_RETURNED);
    return 0;
}

#else
typedef int desksense_step2_integrated_disabled_t;
#endif
