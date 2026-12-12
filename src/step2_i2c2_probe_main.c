#if defined(DESKSENSE_STEP2_I2C2_PROBE_BUILD)

#include <stdarg.h>
#include <stdio.h>

#include "board_led.h"
#include "diagnostic_uart.h"
#include "hw_i2c2.h"
#include "i2c2_address_probe.h"
#include "system_clock.h"
#include "FreeRTOS.h"
#include "task.h"

#define PROBE_POWER_SETTLE_MS 150U

static void wait_for_reset(void)
{
    for (;;) {
        __WFI();
    }
}

static void fatal(void)
{
    BoardLed_ShowFatalFault();
    wait_for_reset();
}

void DeskSense_AssertFailed(uint32_t line)
{
    (void)line;
    fatal();
}

void vApplicationMallocFailedHook(void)
{
    fatal();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name;
    fatal();
}

static void report(const char *format, ...)
{
    static char line[160];
    va_list args;
    va_start(args, format);
    int length = vsnprintf(line, sizeof line, format, args);
    va_end(args);
    if (length <= 0 || (size_t)length >= sizeof line ||
        DiagnosticUart_Transmit((const uint8_t *)line, (uint16_t)length) != HAL_OK) {
        fatal();
    }
}

int main(void)
{
    if (HAL_Init() != HAL_OK) {
        fatal();
    }
    BoardLed_Init();
    if (SystemClock_Config() != DESKSENSE_CLOCK_OK) {
        fatal();
    }
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    if (HAL_InitTick(TICK_INT_PRIORITY) != HAL_OK ||
        DiagnosticUart_Init() != HAL_OK) {
        fatal();
    }
    report("DeskSense PHASE2-STEP2.3 hardware I2C2 diagnostic\r\n");
    HwI2c2Result result = HwI2c2_Init();
    report("I2C2_INIT=%s SCL=PF1 SDA=PF0 AF=4 MODE=OPEN_DRAIN\r\n",
           HwI2c2_ResultName(result));
    report("BUS_CLOCK_TARGET=%lu PCLK1=%lu\r\n",
           (unsigned long)HW_I2C2_CLOCK_HZ, (unsigned long)HAL_RCC_GetPCLK1Freq());
    if (result == HW_I2C2_OK) {
        HwI2c2BusState state;
        HAL_Delay(PROBE_POWER_SETTLE_MS);
        result = HwI2c2_GetBusState(&state);
        report("I2C2_IDLE=%s scl_high=%u sda_high=%u busy=%u\r\n",
               HwI2c2_ResultName(result), (unsigned)state.scl_high,
               (unsigned)state.sda_high, (unsigned)state.busy);
    }

    I2c2ProbeReport scan = I2c2Probe_Run();
    for (unsigned i = 0U; i < I2C2_PROBE_TARGETS; ++i) {
        const I2c2ProbeEntry *entry = &scan.entries[i];
        const char *name = entry->result == HW_I2C2_OK
                         ? "ACK" : HwI2c2_ResultName(entry->result);
        report("PROBE address=0x%02X candidate=%s attempts=%u result=%s\r\n",
               (unsigned)entry->address7, entry->candidate,
               (unsigned)entry->attempts, name);
    }
    report("SUMMARY attempted=%u ack=%u failed=%u skipped=%u\r\n",
           (unsigned)scan.attempted, (unsigned)scan.ack,
           (unsigned)scan.failed, (unsigned)scan.skipped);
    wait_for_reset();
    return 0;
}

#else
typedef int desksense_step2_i2c2_probe_disabled_t;
#endif
