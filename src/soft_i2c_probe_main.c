#if defined(DESKSENSE_STEP2_PROBE_BUILD)

#include <stdio.h>
#include <string.h>

#include "board_led.h"
#include "diagnostic_uart.h"
#include "FreeRTOS.h"
#include "soft_i2c.h"
#include "soft_i2c_stm32.h"
#include "stm32f4xx_hal.h"
#include "system_clock.h"
#include "task.h"

static SoftI2c_Bus s_probe_bus;
static char s_probe_line[128];

static void Probe_Report(const char *text)
{
    size_t length;

    if (text == NULL) {
        return;
    }
    length = strlen(text);
    if ((length > 0U) && (length < DIAGNOSTIC_UART_MAX_TX_BYTES)) {
        (void)DiagnosticUart_Transmit((const uint8_t *)text,
                                      (uint16_t)length);
    }
}

static void Probe_Fatal(void)
{
    BoardLed_ShowFatalFault();
    for (;;) {
        __WFI();
    }
}

void DeskSense_AssertFailed(uint32_t line)
{
    (void)line;
    Probe_Fatal();
}

void vApplicationMallocFailedHook(void)
{
    Probe_Fatal();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name;
    Probe_Fatal();
}

static void Probe_ReportResult(const char *key, SoftI2c_Result result)
{
    int length = snprintf(s_probe_line, sizeof(s_probe_line), "%s=%s\r\n",
                          key, SoftI2c_ResultName(result));
    if ((length > 0) && ((size_t)length < sizeof(s_probe_line))) {
        Probe_Report(s_probe_line);
    }
}

int main(void)
{
    SystemClockStatus clock_status;
    SoftI2c_Result result;
    int length;

    if (HAL_Init() != HAL_OK) {
        Probe_Fatal();
    }
    BoardLed_Init();

    clock_status = SystemClock_Config();
    if (clock_status != DESKSENSE_CLOCK_OK) {
        Probe_Fatal();
    }
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    if (HAL_InitTick(TICK_INT_PRIORITY) != HAL_OK) {
        Probe_Fatal();
    }
    if (DiagnosticUart_Init() != HAL_OK) {
        Probe_Fatal();
    }

    Probe_Report("DeskSense PHASE2-STEP2.1 address probe\r\n");
    length = snprintf(s_probe_line, sizeof(s_probe_line),
                      "CLK=PLL SYSCLK=%lu HCLK=%luHz\r\n",
                      (unsigned long)HAL_RCC_GetSysClockFreq(),
                      (unsigned long)HAL_RCC_GetHCLKFreq());
    if ((length > 0) && ((size_t)length < sizeof(s_probe_line))) {
        Probe_Report(s_probe_line);
    }

    result = SoftI2cStm32_Init(&s_probe_bus);
    Probe_ReportResult("I2C_INIT", result);
    if (result != SOFT_I2C_OK) {
        Probe_Fatal();
    }

    result = SoftI2c_CheckIdle(&s_probe_bus);
    Probe_ReportResult("I2C_IDLE", result);
    if (result == SOFT_I2C_BUS_BUSY) {
        result = SoftI2c_RecoverBus(&s_probe_bus);
        Probe_ReportResult("I2C_RECOVERY", result);
    }
    if (result != SOFT_I2C_OK) {
        Probe_Report("PROBE result=NOT_RUN model=UNIDENTIFIED\r\n");
        Probe_Fatal();
    }

    result = SoftI2c_ProbeAddress(&s_probe_bus, 0x38U);
    if (result == SOFT_I2C_OK) {
        Probe_Report("PROBE address=0x38 ACK model=UNIDENTIFIED\r\n");
    } else if (result == SOFT_I2C_ADDRESS_NACK) {
        Probe_Report("PROBE address=0x38 NACK model=UNIDENTIFIED\r\n");
    } else {
        Probe_ReportResult("PROBE_ERROR", result);
        Probe_Report("PROBE result=NOT_CONFIRMED model=UNIDENTIFIED\r\n");
    }

    for (;;) {
        __WFI();
    }
}

#else

typedef int desksense_step2_probe_main_disabled_t;

#endif
