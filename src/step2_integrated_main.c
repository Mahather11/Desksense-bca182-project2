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
#include "environmental_task.h"
#include "optical_task.h"
#if defined(DESKSENSE_MOTION_TASK_BUILD)
#include "motion_task.h"
#include "motion_status.h"
#endif
#if defined(DESKSENSE_MUTEX_CONTENTION_BUILD)
#include "mutex_contention_diag.h"
#endif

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
static TaskHandle_t s_environmental_task;
static TaskHandle_t s_optical_task;
static OpticalTaskConfig s_optical_config;
#if defined(DESKSENSE_MOTION_TASK_BUILD)
static TaskHandle_t s_motion_task;
static MotionTaskConfig s_motion_config;
static MotionEventCursor s_motion_cursor;
#endif
static volatile uint32_t s_fault_code;
static volatile uint32_t s_fault_line;
static volatile uint32_t s_foundation_task_count;
static volatile const char *s_fault_task_name;
static I2c2BusMutex s_i2c2_bus_mutex;
static bool s_creating_snapshot_queues;
static bool s_uart_timed_out;
#if defined(DESKSENSE_MUTEX_CONTENTION_BUILD)
static bool s_creating_mutex_diagnostic;
#endif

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

static bool Integrated_Transmit(const uint8_t *data, uint16_t length)
{
    const HAL_StatusTypeDef status = DiagnosticUart_Transmit(data, length);
    s_uart_timed_out = status == HAL_TIMEOUT;
    return status == HAL_OK;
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
    return Integrated_Transmit((const uint8_t *)line, (uint16_t)length);
}

static void Integrated_PrepareI2c2(void)
{
    HwI2c2BusState state = {0};
    HwI2c2Recovery recovery = {0};
    const HwI2c2Result init = HwI2c2_Init();
    HwI2c2Result result = init;

    if (init == HW_I2C2_OK) {
        HAL_Delay(AP3216C_POWER_SETTLE_MS);
        result = HwI2c2_GetBusState(&state);
        if (result == HW_I2C2_LINES_LOW || result == HW_I2C2_BUSY) {
            result = HwI2c2_RecoverBus(&recovery);
            state = recovery.after;
        }
    }
    s_optical_config.mutex = &s_i2c2_bus_mutex;
    s_optical_config.startup_bus_error = result;
#if defined(DESKSENSE_MOTION_TASK_BUILD)
    s_motion_config.mutex = &s_i2c2_bus_mutex;
    s_motion_config.startup_bus_error = result;
#endif
    if (init != HW_I2C2_OK) {
        if (!Integrated_Report("i2c2 init=%s state=UNAVAILABLE\r\n", HwI2c2_ResultName(init))) {
            Integrated_Fail(INTEGRATED_FAULT_UART_TX);
        }
        return;
    }
    if (!Integrated_Report("i2c2 init=%s final=%s scl=%u sda=%u busy=%u "
                           "recovery=%u pulses=%u stop=%u\r\n",
                           HwI2c2_ResultName(init), HwI2c2_ResultName(result),
                           (unsigned)state.scl_high, (unsigned)state.sda_high,
                           (unsigned)state.busy, (unsigned)recovery.attempted,
                           recovery.pulses, (unsigned)recovery.stop_sent)) {
        Integrated_Fail(INTEGRATED_FAULT_UART_TX);
    }
}

static const char *Integrated_SampleState(SensorSampleStatus status)
{
    switch (status) {
    case SENSOR_SAMPLE_CURRENT:          return "CURRENT";
    case SENSOR_SAMPLE_STALE:            return "STALE";
    case SENSOR_SAMPLE_INVALID:          return "INVALID";
    case SENSOR_SAMPLE_NEVER_SUCCESSFUL: return "NEVER_SUCCESSFUL";
    }
    return "INVALID";
}

static void Integrated_ScaledHundredths(char *value, size_t capacity, float reading)
{
    const long rounded = (long)(reading * 100.0f + (reading >= 0.0f ? 0.5f : -0.5f));
    const unsigned long magnitude = (unsigned long)(rounded < 0 ? -rounded : rounded);
    (void)snprintf(value, capacity, "%s%lu.%02lu", rounded < 0 ? "-" : "",
                   magnitude / 100UL, magnitude % 100UL);
}

static bool Integrated_ReportEnvironmental(void)
{
    EnvironmentalSnapshot snapshot;
    const SnapshotIpcResult result = SensorSnapshotIpc_PeekEnvironmental(&snapshot);
    const unsigned long stack_bytes =
        (unsigned long)uxTaskGetStackHighWaterMark(s_environmental_task) * sizeof(StackType_t);

    if (result == SNAPSHOT_IPC_EMPTY) {
        return Integrated_Report("env seq=NA state=EMPTY valid=0 age_ms=NA "
                                 "temp_c=NA rh_pct=NA envStack=%luB\r\n", stack_bytes);
    }
    if (result != SNAPSHOT_IPC_OK) {
        return false;
    }

    const uint32_t now = (uint32_t)xTaskGetTickCount();
    const SensorSampleValidity validity = snapshot.meta.validity;
    const SensorSampleStatus status =
        SensorSnapshot_Status(validity, now, SENSOR_ENVIRONMENT_STALE_TICKS);
    char age[11] = "NA";
    char temperature[14] = "NA";
    char humidity[14] = "NA";
    if (validity.has_successful_sample) {
        (void)snprintf(age, sizeof age, "%lu",
                       (unsigned long)DiagnosticStatus_ElapsedTicks(now, validity.last_success_tick));
    }
    if (status == SENSOR_SAMPLE_CURRENT) {
        Integrated_ScaledHundredths(temperature, sizeof temperature, snapshot.sample.temperature_celsius);
        Integrated_ScaledHundredths(humidity, sizeof humidity, snapshot.sample.humidity_percent);
    }

    return Integrated_Report("env seq=%lu state=%s valid=%u age_ms=%s temp_c=%s rh_pct=%s "
                             "error=%s comm=%lu failures=%lu misses=%lu skipped=%lu envStack=%luB\r\n",
                             (unsigned long)snapshot.meta.sequence,
                             Integrated_SampleState(status),
                             (unsigned)(status == SENSOR_SAMPLE_CURRENT), age, temperature, humidity,
                             AhtSensor_ResultName(snapshot.driver_error),
                             (unsigned long)snapshot.meta.communication_errors,
                             (unsigned long)snapshot.meta.acquisition_failures,
                             (unsigned long)snapshot.meta.deadline_misses,
                             (unsigned long)snapshot.meta.skipped_periods, stack_bytes);
}

static const char *Integrated_OpticalValue(char *text, size_t capacity,
                                           SensorSampleStatus status, uint16_t raw)
{
    if (status != SENSOR_SAMPLE_CURRENT) {
        return "NA";
    }
    (void)snprintf(text, capacity, "%u", (unsigned)raw);
    return text;
}

static bool Integrated_ReportOptical(void)
{
    OpticalSnapshot snapshot;
    const SnapshotIpcResult result = SensorSnapshotIpc_PeekOptical(&snapshot);
    const unsigned long stack_bytes =
        (unsigned long)uxTaskGetStackHighWaterMark(s_optical_task) * sizeof(StackType_t);

    if (result == SNAPSHOT_IPC_EMPTY) {
        return Integrated_Report("opt seq=NA state=EMPTY optStack=%luB\r\n", stack_bytes);
    }
    if (result != SNAPSHOT_IPC_OK) {
        return false;
    }

    const uint32_t now = xTaskGetTickCount();
    const SensorSampleStatus als = SensorSnapshot_Status(snapshot.als, now, SENSOR_OPTICAL_STALE_TICKS);
    const SensorSampleStatus ps = SensorSnapshot_Status(snapshot.proximity, now, SENSOR_OPTICAL_STALE_TICKS);
    const SensorSampleStatus ir = SensorSnapshot_Status(snapshot.ir, now, SENSOR_OPTICAL_STALE_TICKS);
    const Ap3216cSample *sample = &snapshot.sample;
    char als_raw[6];
    char ps_raw[6];
    char ir_raw[6];
    char lux[12] = "NA";
    if (als == SENSOR_SAMPLE_CURRENT && sample->lux_available) {
        (void)snprintf(lux, sizeof lux, "%lu.%04lu",
                       (unsigned long)(sample->lux_x10000 / 10000U),
                       (unsigned long)(sample->lux_x10000 % 10000U));
    }

    return Integrated_Report("opt seq=%lu als=%s/%s lux_est=%s sat=%u ps=%s/%s obj=%s "
                             "ps_ov=%u ir=%s/%s ir_ov=%u\r\n",
                             (unsigned long)snapshot.meta.sequence,
                             Integrated_SampleState(als),
                             Integrated_OpticalValue(als_raw, sizeof als_raw, als, sample->als.raw),
                             lux, (unsigned)sample->als_full_scale,
                             Integrated_SampleState(ps),
                             Integrated_OpticalValue(ps_raw, sizeof ps_raw, ps, sample->ps.raw),
                             ps == SENSOR_SAMPLE_CURRENT ? (sample->object_detected ? "1" : "0") : "NA",
                             (unsigned)sample->ps_overflow, Integrated_SampleState(ir),
                             Integrated_OpticalValue(ir_raw, sizeof ir_raw, ir, sample->ir.raw),
                             (unsigned)sample->ir_overflow) &&
           Integrated_Report("opt_diag err=%s startup=%s bus=%s lock=%u comm=%lu to=%lu "
                             "fail=%lu miss=%lu skip=%lu optStack=%luB\r\n",
                             Ap3216c_ResultName(snapshot.driver_error),
                             HwI2c2_ResultName(snapshot.startup_bus_error),
                             HwI2c2_ResultName(snapshot.bus_error), (unsigned)snapshot.mutex_error,
                             (unsigned long)snapshot.meta.communication_errors,
                             (unsigned long)snapshot.meta.mutex_timeouts,
                             (unsigned long)snapshot.meta.acquisition_failures,
                             (unsigned long)snapshot.meta.deadline_misses,
                             (unsigned long)snapshot.meta.skipped_periods, stack_bytes) &&
           Integrated_Report("opt_timing wait=%lu held=%lu held_max=%lu io=%lu ticks\r\n",
                             (unsigned long)snapshot.mutex_wait_ticks,
                             (unsigned long)snapshot.mutex_owned_ticks,
                             (unsigned long)snapshot.mutex_owned_ticks_max,
                             (unsigned long)snapshot.i2c2_transaction_ticks);
}

#if defined(DESKSENSE_MOTION_TASK_BUILD)
static bool Integrated_ReportMotion(void)
{
    MotionSnapshot snapshot;
    const SnapshotIpcResult result = SensorSnapshotIpc_PeekMotion(&snapshot);
    if (result != SNAPSHOT_IPC_OK && result != SNAPSHOT_IPC_EMPTY) {
        return false;
    }
    const unsigned long stack_bytes =
        (unsigned long)uxTaskGetStackHighWaterMark(s_motion_task) * sizeof(StackType_t);
    return MotionStatus_Report(result == SNAPSHOT_IPC_OK ? &snapshot : NULL,
                               xTaskGetTickCount(), stack_bytes, &s_motion_cursor,
                               Integrated_Transmit);
}
#endif

static bool Integrated_SendHealth(const char *record, uint16_t length)
{
    /* A higher-priority acquisition can stretch a polling UART send.
     * On timeout, discard this report cycle and resync at the next one. */
    const bool sent = (!s_uart_timed_out || Integrated_Report("\r\n")) &&
           Integrated_Transmit((const uint8_t *)record, length) &&
           Integrated_ReportEnvironmental() && Integrated_ReportOptical();
#if defined(DESKSENSE_MUTEX_CONTENTION_BUILD)
    return sent && MutexContentionDiag_Report(Integrated_Transmit);
#elif defined(DESKSENSE_MOTION_TASK_BUILD)
    return sent && Integrated_ReportMotion();
#else
    return sent;
#endif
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

        if (!Integrated_SendHealth(record, (uint16_t)record_length) && !s_uart_timed_out) {
            Integrated_Fail(INTEGRATED_FAULT_UART_TX);
        }
    }
}

void vApplicationMallocFailedHook(void)
{
    /* Let snapshot Init delete earlier queues before main fails startup. */
#if defined(DESKSENSE_MUTEX_CONTENTION_BUILD)
    if (s_creating_mutex_diagnostic) {
        return;
    }
#endif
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
            "HEAP=32768B ENV=0x38 ENV_MODEL=UNCONFIRMED OPT=0x1E"
#if defined(DESKSENSE_MOTION_TASK_BUILD)
            " MOTION=0x68"
#endif
            "\r\n",
            (unsigned long)HAL_GetHalVersion(),
            tskKERNEL_VERSION_NUMBER)) {
        Integrated_Fail(INTEGRATED_FAULT_UART_TX);
    }

    Integrated_PrepareI2c2();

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

    task_result = xTaskCreate(
        EnvironmentalTask_Run,
        "environmental",
        ENVIRONMENTAL_TASK_STACK_WORDS,
        NULL,
        ENVIRONMENTAL_TASK_PRIORITY,
        &s_environmental_task);
    if (task_result != pdPASS) {
        Integrated_Fail(INTEGRATED_FAULT_TASK_CREATE);
    }

    task_result = xTaskCreate(
        OpticalTask_Run,
        "optical",
        OPTICAL_TASK_STACK_WORDS,
        &s_optical_config,
        OPTICAL_TASK_PRIORITY,
        &s_optical_task);
    if (task_result != pdPASS) {
        Integrated_Fail(INTEGRATED_FAULT_TASK_CREATE);
    }

#if defined(DESKSENSE_MOTION_TASK_BUILD)
    task_result = xTaskCreate(
        MotionTask_Run,
        "motion",
        MOTION_TASK_STACK_WORDS,
        &s_motion_config,
        MOTION_TASK_PRIORITY,
        &s_motion_task);
    if (task_result != pdPASS) {
        Integrated_Fail(INTEGRATED_FAULT_TASK_CREATE);
    }
#endif

#if defined(DESKSENSE_MUTEX_CONTENTION_BUILD)
    s_creating_mutex_diagnostic = true;
    MutexContentionDiag_Start();
    s_creating_mutex_diagnostic = false;
#endif
    vTaskStartScheduler();
    Integrated_Fail(INTEGRATED_FAULT_SCHEDULER_RETURNED);
    return 0;
}

#else
typedef int desksense_step2_integrated_disabled_t;
#endif
