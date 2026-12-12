#if defined(DESKSENSE_STEP2_ENV_BUILD)

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "aht_sensor.h"
#include "aht_sensor_soft_i2c.h"
#include "board_led.h"
#include "diagnostic_uart.h"
#include "FreeRTOS.h"
#include "soft_i2c.h"
#include "soft_i2c_stm32.h"
#include "stm32f4xx_hal.h"
#include "system_clock.h"
#include "task.h"

#define STEP2_ENV_UART_LINE_CAPACITY 192U
#define STEP2_ENV_INTERVAL_MS 2000U

static SoftI2c_Bus s_sensor_bus;
static AhtSensorSoftI2c s_i2c_adapter;
static AhtSensor_Port s_sensor_port;
static AhtSensor s_sensor;
static char s_uart_line[STEP2_ENV_UART_LINE_CAPACITY];

static void Step2Env_DelayMs(void *context, uint32_t milliseconds)
{
    (void)context;
    HAL_Delay(milliseconds);
}

static void Step2Env_Fatal(void)
{
    BoardLed_ShowFatalFault();
    for (;;) {
        __WFI();
    }
}

void DeskSense_AssertFailed(uint32_t line)
{
    (void)line;
    Step2Env_Fatal();
}

void vApplicationMallocFailedHook(void)
{
    Step2Env_Fatal();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name;
    Step2Env_Fatal();
}

static void Step2Env_Log(const char *line)
{
    size_t length;

    if (line == NULL) {
        return;
    }
    length = strlen(line);
    if ((length == 0U) || (length >= DIAGNOSTIC_UART_MAX_TX_BYTES) ||
        (DiagnosticUart_Transmit((const uint8_t *)line,
                                 (uint16_t)length) != HAL_OK)) {
        Step2Env_Fatal();
    }
}

static void Step2Env_ReportInit(AhtSensor_Result result)
{
    int length;

    if (result == AHT_SENSOR_OK) {
        Step2Env_Log("INIT=OK status=CALIBRATED_READY no_init_write\r\n");
        return;
    }
    length = snprintf(s_uart_line, sizeof(s_uart_line),
                      "INIT=NOT_READY error=%s\r\n",
                      AhtSensor_ResultName(result));
    if ((length < 0) || ((size_t)length >= sizeof(s_uart_line))) {
        Step2Env_Fatal();
    }
    Step2Env_Log(s_uart_line);
}

static void Step2Env_ReportMeasurement(uint32_t sequence,
                                       AhtSensor_Result result,
                                       const AhtSensor_Measurement *sample)
{
    int length;
    uint32_t uptime_ms = HAL_GetTick();

    if ((result == AHT_SENSOR_OK) && (sample != NULL) && sample->valid) {
        int32_t temperature_hundredths =
            (int32_t)(sample->temperature_celsius * 100.0f +
                      ((sample->temperature_celsius >= 0.0f) ? 0.5f : -0.5f));
        uint32_t temperature_magnitude =
            (uint32_t)((temperature_hundredths < 0)
                           ? -temperature_hundredths
                           : temperature_hundredths);
        uint32_t humidity_hundredths =
            (uint32_t)(sample->humidity_percent * 100.0f + 0.5f);
        const char *temperature_sign =
            (temperature_hundredths < 0) ? "-" : "";
        length = snprintf(s_uart_line, sizeof(s_uart_line),
                          "seq=%lu uptime_ms=%lu valid=1 temp_c=%s%lu.%02lu "
                          "rh_pct=%lu.%02lu error=NONE\r\n",
                          (unsigned long)sequence,
                          (unsigned long)uptime_ms,
                          temperature_sign,
                          (unsigned long)(temperature_magnitude / 100U),
                          (unsigned long)(temperature_magnitude % 100U),
                          (unsigned long)(humidity_hundredths / 100U),
                          (unsigned long)(humidity_hundredths % 100U));
    } else {
        length = snprintf(s_uart_line, sizeof(s_uart_line),
                          "seq=%lu uptime_ms=%lu valid=0 temp_c=NA "
                          "rh_pct=NA error=%s\r\n",
                          (unsigned long)sequence,
                          (unsigned long)uptime_ms,
                          AhtSensor_ResultName(result));
    }

    if ((length < 0) || ((size_t)length >= sizeof(s_uart_line))) {
        Step2Env_Fatal();
    }
    Step2Env_Log(s_uart_line);
}

static bool Step2Env_WriteBanner(void)
{
    static const char banner[] =
        "DeskSense PHASE2-STEP2.2 environmental diagnostic\r\n"
        "ADDRESS=0x38 PROTOCOL=AHT21_CANDIDATE MODEL=UNCONFIRMED\r\n";
    return DiagnosticUart_Transmit((const uint8_t *)banner,
                                   (uint16_t)(sizeof(banner) - 1U)) == HAL_OK;
}

int main(void)
{
    SystemClockStatus clock_status;
    SoftI2c_Result bus_result;
    AhtSensor_Result sensor_result;
    uint32_t sequence = 0U;
    uint32_t cycle_deadline;
    AhtSensor_Result last_init_result = AHT_SENSOR_NOT_INITIALIZED;
    bool init_reported = false;

    if (HAL_Init() != HAL_OK) {
        Step2Env_Fatal();
    }
    BoardLed_Init();
    clock_status = SystemClock_Config();
    if (clock_status != DESKSENSE_CLOCK_OK) {
        Step2Env_Fatal();
    }
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    if (HAL_InitTick(TICK_INT_PRIORITY) != HAL_OK) {
        Step2Env_Fatal();
    }
    if (DiagnosticUart_Init() != HAL_OK) {
        Step2Env_Fatal();
    }
    if (!Step2Env_WriteBanner()) {
        Step2Env_Fatal();
    }

    bus_result = SoftI2cStm32_Init(&s_sensor_bus);
    if (bus_result != SOFT_I2C_OK) {
        Step2Env_Log("I2C_INIT=FAILED\r\n");
        Step2Env_Fatal();
    }
    if (!AhtSensorSoftI2c_Bind(&s_i2c_adapter, &s_sensor_bus,
                                Step2Env_DelayMs, NULL, &s_sensor_port) ||
        (AhtSensor_Bind(&s_sensor, &s_sensor_port,
                        AHT_SENSOR_ADDRESS7_DEFAULT) != AHT_SENSOR_OK)) {
        Step2Env_Fatal();
    }

    Step2Env_Log("I2C_INIT=OK SCL=PE0 SDA=PE1\r\n");
    bus_result = SoftI2c_CheckIdle(&s_sensor_bus);
    if (bus_result != SOFT_I2C_OK) {
        int length = snprintf(s_uart_line, sizeof(s_uart_line),
                              "I2C_IDLE=%s\r\n",
                              SoftI2c_ResultName(bus_result));
        if ((length > 0) && ((size_t)length < sizeof(s_uart_line))) {
            Step2Env_Log(s_uart_line);
        }
        Step2Env_Fatal();
    }
    Step2Env_Log("I2C_IDLE=OK\r\n");

    cycle_deadline = HAL_GetTick();

    for (;;) {
        AhtSensor_Measurement sample = {0};
        AhtSensor_Result init_result = AHT_SENSOR_OK;
        uint32_t cycle_start = cycle_deadline;

        if (!s_sensor.initialized) {
            init_result = AhtSensor_Initialize(&s_sensor);
            if (!init_reported || (init_result != last_init_result)) {
                Step2Env_ReportInit(init_result);
                last_init_result = init_result;
                init_reported = true;
            }
            sensor_result = init_result;
        } else {
            sensor_result = AHT_SENSOR_OK;
        }
        if (sensor_result == AHT_SENSOR_OK) {
            sensor_result = AhtSensor_Read(&s_sensor, &sample);
        }
        ++sequence;
        Step2Env_ReportMeasurement(sequence, sensor_result, &sample);

        cycle_deadline = cycle_start + STEP2_ENV_INTERVAL_MS;
        while ((int32_t)(cycle_deadline - HAL_GetTick()) > 0) {
            HAL_Delay(1U);
        }
        if ((int32_t)(HAL_GetTick() - cycle_deadline) > 0) {
            cycle_deadline = HAL_GetTick();
        }
    }
}

#else

typedef int desksense_step2_env_main_disabled_t;

#endif
