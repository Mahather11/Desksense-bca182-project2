#if defined(DESKSENSE_STEP2_AP3216C_BUILD)

#include <stdarg.h>
#include <stdio.h>

#include "ap3216c.h"
#include "board_led.h"
#include "diagnostic_uart.h"
#include "FreeRTOS.h"
#include "system_clock.h"
#include "task.h"

static void stop(void)
{
    BoardLed_ShowFatalFault();
    for (;;) {
        __WFI();
    }
}

void DeskSense_AssertFailed(uint32_t line)
{
    (void)line;
    stop();
}

void vApplicationMallocFailedHook(void)
{
    stop();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name;
    stop();
}

static void report(const char *format, ...)
{
    static char line[DIAGNOSTIC_UART_MAX_TX_BYTES];
    va_list args;
    va_start(args, format);
    int n = vsnprintf(line, sizeof line, format, args);
    va_end(args);
    if (n <= 0 || (size_t)n >= sizeof line ||
        DiagnosticUart_Transmit((const uint8_t *)line, (uint16_t)n) != HAL_OK) {
        stop();
    }
}

/* Blocking data HAL may return before STOP has cleared. Keep a tick of
 * bus-free margin before the next transaction's idle precheck. */
static HwI2c2Result read_register(uint8_t address7, uint8_t reg, uint8_t *data,
                                 uint16_t length)
{
    HAL_Delay(1U);
    return HwI2c2_ReadRegister(address7, reg, data, length);
}

static HwI2c2Result write_register(uint8_t address7, uint8_t reg, const uint8_t *data,
                                  uint16_t length)
{
    HAL_Delay(1U);
    return HwI2c2_WriteRegister(address7, reg, data, length);
}

static const char *flag_text(bool known, bool value)
{
    return known ? (value ? "1" : "0") : "NA";
}

static const char *raw_text(const Ap3216cChannel *channel, char buffer[6])
{
    if (channel->result != AP3216C_OK) {
        return "NA";
    }
    (void)snprintf(buffer, 6U, "%u", (unsigned)channel->raw);
    return buffer;
}

static const char *channel_state(const Ap3216cChannel *channel)
{
    return channel->result == AP3216C_COMMUNICATION_FAILURE
           ? HwI2c2_ResultName(channel->bus_result) : Ap3216c_ResultName(channel->result);
}

static void report_sample(uint32_t seq, uint32_t tick, Ap3216cResult result,
                          const Ap3216cSample *s)
{
    char als[6], ps[6], ir[6], lux[16];
    const char *lux_text = "NA";
    const bool als_valid = s->als.result == AP3216C_OK;
    const bool ps_valid = s->ps.result == AP3216C_OK;
    const bool ir_valid = s->ir.result == AP3216C_OK;
    if (s->lux_available) {
        (void)snprintf(lux, sizeof lux, "%lu.%04lu",
                       (unsigned long)(s->lux_x10000 / 10000U),
                       (unsigned long)(s->lux_x10000 % 10000U));
        lux_text = lux;
    }
    report("seq=%lu uptime_ms=%lu als_valid=%u als_raw=%s lux=%s als_full_scale=%s "
           "ps_valid=%u ps_raw=%s ir_valid=%u ir_raw=%s object_detected=%s "
           "ir_overflow=%s ps_overflow=%s als_status=%s ps_status=%s ir_status=%s "
           "error=%s\r\n",
           (unsigned long)seq, (unsigned long)tick,
           (unsigned)als_valid, raw_text(&s->als, als), lux_text,
           flag_text(als_valid, s->als_full_scale),
           (unsigned)ps_valid, raw_text(&s->ps, ps), (unsigned)ir_valid,
           raw_text(&s->ir, ir), flag_text(ps_valid, s->object_detected),
           flag_text(ir_valid || s->ir_overflow, s->ir_overflow),
           flag_text(ps_valid || s->ps_overflow || s->ps.result == AP3216C_INVALID_RESPONSE,
                     s->ps_overflow),
           channel_state(&s->als), channel_state(&s->ps), channel_state(&s->ir),
           result == AP3216C_OK ? "NONE" : Ap3216c_ResultName(result));
}

int main(void)
{
    const Ap3216cPort port = {read_register, write_register, HAL_Delay};
    Ap3216c sensor = {0};
    HwI2c2BusState state;
    bool attempted;
    HwI2c2Result bus;
    Ap3216cResult result;
    uint32_t seq = 0U;

    if (HAL_Init() != HAL_OK) {
        stop();
    }
    BoardLed_Init();
    if (SystemClock_Config() != DESKSENSE_CLOCK_OK) {
        stop();
    }
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    if (HAL_InitTick(TICK_INT_PRIORITY) != HAL_OK || DiagnosticUart_Init() != HAL_OK) {
        stop();
    }

    report("DeskSense PHASE2-STEP2.4 AP3216C diagnostic\r\nADDRESS=0x%02X\r\n",
           (unsigned)AP3216C_ADDRESS7);
    bus = HwI2c2_Init();
    report("I2C2_INIT=%s SCL=PF1 SDA=PF0 BUS_CLOCK_TARGET=%lu\r\n",
           HwI2c2_ResultName(bus), (unsigned long)HW_I2C2_CLOCK_HZ);
    if (bus != HW_I2C2_OK) {
        stop();
    }
    HAL_Delay(AP3216C_POWER_SETTLE_MS);
    bus = HwI2c2_GetBusState(&state);
    report("I2C2_IDLE=%s scl_high=%u sda_high=%u busy=%u\r\n", HwI2c2_ResultName(bus),
           (unsigned)state.scl_high, (unsigned)state.sda_high, (unsigned)state.busy);
    if (bus != HW_I2C2_OK) {
        stop();
    }
    bus = HwI2c2_Probe(AP3216C_ADDRESS7, &attempted);
    report("PROBE=%s attempts=%u\r\n", bus == HW_I2C2_OK ? "ACK" : HwI2c2_ResultName(bus),
           (unsigned)attempted);
    if (bus != HW_I2C2_OK) {
        stop();
    }
    result = Ap3216c_Init(&sensor, &port);
    if (result != AP3216C_OK) {
        report("SENSOR_INIT=%s last_reg=0x%02X bus=%s\r\n",
               Ap3216c_ResultName(result), (unsigned)sensor.last_reg,
               HwI2c2_ResultName(sensor.last_bus_result));
        stop();
    }
    report("SENSOR_INIT=OK mode=0x%02X ALS_RANGE=%u ALS_CAL=0x%02X "
           "PS_CFG=0x%02X PS_MEAN=0x%02X PS_WAIT=0x%02X\r\n",
           (unsigned)sensor.mode, (unsigned)sensor.als_range,
           (unsigned)sensor.als_calibration, (unsigned)sensor.ps_config,
           (unsigned)sensor.ps_mean, (unsigned)sensor.ps_wait);
    report("ALS_CONVERSION_PROFILE=REV086_PROVISIONAL first_wait_ms=%lu poll_ms=%lu\r\n",
           (unsigned long)AP3216C_FIRST_CONVERSION_MS, (unsigned long)AP3216C_POLL_MS);
    for (;;) {
        Ap3216cSample sample;
        const uint32_t start = HAL_GetTick();
        result = Ap3216c_Read(&sensor, &sample);
        report_sample(++seq, HAL_GetTick(), result, &sample);
        const uint32_t elapsed = HAL_GetTick() - start;
        if (elapsed < AP3216C_POLL_MS) {
            HAL_Delay(AP3216C_POLL_MS - elapsed);
        }
    }
}

#else
typedef int desksense_step2_ap3216c_disabled_t;
#endif
