#if !defined(DESKSENSE_STEP2_PROBE_BUILD) && !defined(DESKSENSE_STEP2_ENV_BUILD)
#include <stdint.h>
#include <stdio.h>

#include "stm32f4xx_hal.h"
#include "FreeRTOS.h"
#include "portable.h"
#include "task.h"
#include "system_clock.h"
#include "board_led.h"
#include "diagnostic_uart.h"
#include "diagnostic_status.h"

enum {
    DESKSENSE_FAULT_NONE = 0U,
    DESKSENSE_FAULT_HAL_INIT = 1U,
    DESKSENSE_FAULT_SYSTEM_CLOCK = 2U,
    DESKSENSE_FAULT_HAL_TIMEBASE = 3U,
    DESKSENSE_FAULT_TASK_CREATE = 4U,
    DESKSENSE_FAULT_SCHEDULER_RETURNED = 5U,
    DESKSENSE_FAULT_MALLOC = 6U,
    DESKSENSE_FAULT_STACK_OVERFLOW = 7U,
    DESKSENSE_FAULT_ASSERT = 8U,
    DESKSENSE_FAULT_UART_INIT = 9U,
    DESKSENSE_FAULT_UART_TX = 10U,
    DESKSENSE_FAULT_DIAGNOSTIC_FORMAT = 11U
};

/* Aligned 32-bit counters have one writer apiece and are atomic on Cortex-M4. */
volatile uint32_t g_deskSenseFaultCode = DESKSENSE_FAULT_NONE;
volatile uint32_t g_deskSenseClockStatus = DESKSENSE_CLOCK_OK;
volatile uint32_t g_deskSenseFaultLine = 0U;
volatile const char *g_deskSenseFaultTaskName = 0;
volatile uint32_t g_diagTask250msCount = 0U;
volatile uint32_t g_diagTask1000msCount = 0U;

#define DIAGNOSTIC_TASK_A_STACK_WORDS 192U
#define DIAGNOSTIC_TASK_B_STACK_WORDS 384U
#define DESKSENSE_CUBEF4_VERSION "1.28.3"
#define STARTUP_BANNER_CAPACITY 320U

static TaskHandle_t s_diagnostic_task_a;
static TaskHandle_t s_diagnostic_task_b;
static char s_startup_banner[STARTUP_BANNER_CAPACITY];

static void DeskSense_Stop(uint32_t fault_code)
{
    __disable_irq();
    g_deskSenseFaultCode = fault_code;
    if (BoardLed_IsInitialized()) {
        BoardLed_ShowFatalFault();
    }
    for (;;) {
        __NOP();
    }
}

void DeskSense_AssertFailed(uint32_t line)
{
    g_deskSenseFaultLine = line;
    DeskSense_Stop(DESKSENSE_FAULT_ASSERT);
}

static const char *DeskSense_ClockSourceName(void)
{
    switch (RCC->CFGR & RCC_CFGR_SWS) {
    case RCC_SYSCLKSOURCE_STATUS_HSI:
        return "HSI";
    case RCC_SYSCLKSOURCE_STATUS_HSE:
        return "HSE";
    case RCC_SYSCLKSOURCE_STATUS_PLLCLK:
        return "PLL";
    default:
        return "UNKNOWN";
    }
}

static const char *DeskSense_ClockStatusName(SystemClockStatus status)
{
    switch (status) {
    case DESKSENSE_CLOCK_OK:
        return "OK";
    case DESKSENSE_CLOCK_HSE_FAILED:
        return "HSE_FAIL_HSI_FALLBACK";
    default:
        return "FALLBACK_FAILED";
    }
}

static bool DeskSense_WriteStartupBanner(SystemClockStatus clock_status)
{
    RCC_ClkInitTypeDef clock_config = {0};
    uint32_t flash_latency = 0U;
    int length;

    HAL_RCC_GetClockConfig(&clock_config, &flash_latency);
    (void)clock_config;
    (void)flash_latency;

    length = snprintf(
        s_startup_banner,
        sizeof(s_startup_banner),
        "DeskSense DIAG-1.7 MCU=STM32F407ZGT6 CubeF4=%s HAL=0x%08lX "
        "FreeRTOS=%s\r\n"
        "CLK_CFG=HSE8MHz_PLL(M8,N336,P2,Q7) src=%s status=%s "
        "SYSCLK=%lu HCLK=%lu APB1=%lu APB2=%lu Hz\r\n"
        "HAL_TICK=TIM6_1ms_IRQ15 FreeRTOS_TICK=%luHz\r\n",
        DESKSENSE_CUBEF4_VERSION,
        (unsigned long)HAL_GetHalVersion(),
        tskKERNEL_VERSION_NUMBER,
        DeskSense_ClockSourceName(),
        DeskSense_ClockStatusName(clock_status),
        (unsigned long)HAL_RCC_GetSysClockFreq(),
        (unsigned long)HAL_RCC_GetHCLKFreq(),
        (unsigned long)HAL_RCC_GetPCLK1Freq(),
        (unsigned long)HAL_RCC_GetPCLK2Freq(),
        (unsigned long)configTICK_RATE_HZ);

    if ((length < 0) || ((size_t)length >= sizeof(s_startup_banner))) {
        return false;
    }

    return (DiagnosticUart_Transmit((const uint8_t *)s_startup_banner,
                                    (uint16_t)length) == HAL_OK);
}

static void DiagnosticTask250ms(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    (void)argument;

    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(250U));
        BoardLed_ToggleRed();
        g_diagTask250msCount++;
    }
}

static void DiagnosticTask1000ms(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    uint32_t previous_rtos_tick = (uint32_t)last_wake;
    uint32_t previous_hal_tick = HAL_GetTick();
    char record[DIAGNOSTIC_STATUS_RECORD_CAPACITY];

    for (;;) {
        DiagnosticStatus status;
        uint32_t rtos_tick;
        uint32_t hal_tick;
        UBaseType_t task_a_high_water_words;
        UBaseType_t task_b_high_water_words;
        size_t record_length = 0U;
        (void)argument;

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1000U));
        BoardLed_ToggleBlue();
        g_diagTask1000msCount++;

        rtos_tick = (uint32_t)xTaskGetTickCount();
        hal_tick = HAL_GetTick();

        status.rtos_tick_delta =
            DiagnosticStatus_ElapsedTicks(rtos_tick, previous_rtos_tick);
        status.hal_tick_delta =
            DiagnosticStatus_ElapsedTicks(hal_tick, previous_hal_tick);
        previous_rtos_tick = rtos_tick;
        previous_hal_tick = hal_tick;

        task_a_high_water_words =
            uxTaskGetStackHighWaterMark(s_diagnostic_task_a);
        task_b_high_water_words =
            uxTaskGetStackHighWaterMark(s_diagnostic_task_b);

        status.rtos_tick = rtos_tick;
        status.hal_tick = hal_tick;
        status.task_a_count = g_diagTask250msCount;
        status.task_b_count = g_diagTask1000msCount;
        status.freertos_free_heap_bytes = (uint32_t)xPortGetFreeHeapSize();
        status.freertos_min_heap_bytes =
            (uint32_t)xPortGetMinimumEverFreeHeapSize();
        status.task_a_stack_high_water_bytes =
            (uint32_t)task_a_high_water_words * (uint32_t)sizeof(StackType_t);
        status.task_b_stack_high_water_bytes =
            (uint32_t)task_b_high_water_words * (uint32_t)sizeof(StackType_t);
        status.fault_code = g_deskSenseFaultCode;

        if (!DiagnosticStatus_Format(record, sizeof(record), &status,
                                     &record_length)) {
            DeskSense_Stop(DESKSENSE_FAULT_DIAGNOSTIC_FORMAT);
        }
        if (DiagnosticUart_Transmit((const uint8_t *)record,
                                    (uint16_t)record_length) != HAL_OK) {
            DeskSense_Stop(DESKSENSE_FAULT_UART_TX);
        }
    }
}

void vApplicationMallocFailedHook(void)
{
    DeskSense_Stop(DESKSENSE_FAULT_MALLOC);
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *task_name)
{
    (void)task;
    g_deskSenseFaultTaskName = task_name;
    DeskSense_Stop(DESKSENSE_FAULT_STACK_OVERFLOW);
}

int main(void)
{
    SystemClockStatus clock_status;

    if (HAL_Init() != HAL_OK) {
        DeskSense_Stop(DESKSENSE_FAULT_HAL_INIT);
    }

    BoardLed_Init();

    clock_status = SystemClock_Config();
    g_deskSenseClockStatus = (uint32_t)clock_status;
    if (clock_status == DESKSENSE_CLOCK_FALLBACK_FAILED) {
        DeskSense_Stop(DESKSENSE_FAULT_SYSTEM_CLOCK);
    }

    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    if (HAL_InitTick(TICK_INT_PRIORITY) != HAL_OK) {
        DeskSense_Stop(DESKSENSE_FAULT_HAL_TIMEBASE);
    }

    if (DiagnosticUart_Init() != HAL_OK) {
        DeskSense_Stop(DESKSENSE_FAULT_UART_INIT);
    }

    if (!DeskSense_WriteStartupBanner(clock_status)) {
        DeskSense_Stop(DESKSENSE_FAULT_UART_TX);
    }

    /* Preserve Step 1.6 policy: a successful HSI fallback is logged then halted. */
    if (clock_status != DESKSENSE_CLOCK_OK) {
        DeskSense_Stop(DESKSENSE_FAULT_SYSTEM_CLOCK);
    }

    if (xTaskCreate(DiagnosticTask250ms, "diag250",
                    DIAGNOSTIC_TASK_A_STACK_WORDS, 0,
                    tskIDLE_PRIORITY + 1U, &s_diagnostic_task_a) != pdPASS) {
        DeskSense_Stop(DESKSENSE_FAULT_TASK_CREATE);
    }

    if (xTaskCreate(DiagnosticTask1000ms, "diag1000",
                    DIAGNOSTIC_TASK_B_STACK_WORDS, 0,
                    tskIDLE_PRIORITY + 1U, &s_diagnostic_task_b) != pdPASS) {
        DeskSense_Stop(DESKSENSE_FAULT_TASK_CREATE);
    }

    vTaskStartScheduler();
    DeskSense_Stop(DESKSENSE_FAULT_SCHEDULER_RETURNED);
}

#endif /* !DESKSENSE_STEP2_PROBE_BUILD */
