#if defined(DESKSENSE_STEP2_ICM20608_BUILD)

#include <stdarg.h>
#include <stdio.h>

#include "board_led.h"
#include "diagnostic_uart.h"
#include "FreeRTOS.h"
#include "icm20608.h"
#include "system_clock.h"
#include "task.h"

#if defined(DESKSENSE_STEP2_ICM20608_READABLE_BUILD)
#include "icm20608_report.h"

static uint32_t read_errors;
#endif

static void report(const char *format, ...);

#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
#include "coldboot_record.h"

static ColdbootRecord s_coldboot_record;

static uint32_t CaptureResetFlags(void)
{
    uint32_t flags = 0U;
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST) != RESET) flags |= 0x01U;
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST) != RESET) flags |= 0x02U;
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST) != RESET) flags |= 0x04U;
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) != RESET) flags |= 0x08U;
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_WWDGRST) != RESET) flags |= 0x10U;
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_LPWRRST) != RESET) flags |= 0x20U;
#if defined(RCC_FLAG_BORRST)
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_BORRST) != RESET) flags |= 0x40U;
#endif
    __HAL_RCC_CLEAR_RESET_FLAGS();
    return flags;
}

static const char *ColdbootStageName(ColdbootStage stage)
{
    switch (stage) {
    case COLDBOOT_RESET_CAUSE: return "RESET_CAUSE";
    case COLDBOOT_I2C_INIT: return "I2C_INIT";
    case COLDBOOT_I2C_IDLE: return "I2C_IDLE";
    case COLDBOOT_I2C_RECOVERY: return "I2C_RECOVERY";
    case COLDBOOT_ADDRESS_PROBE: return "ADDRESS_PROBE";
    case COLDBOOT_WHO_AM_I: return "WHO_AM_I";
    case COLDBOOT_ID_CHECK: return "ID_CHECK";
    case COLDBOOT_SENSOR_INIT: return "SENSOR_INIT";
    case COLDBOOT_SENSOR_READY: return "SENSOR_READY";
    case COLDBOOT_RECORD_OVERFLOW: return "RECORD_OVERFLOW";
    default: return "UNKNOWN";
    }
}

static const char *ColdbootStatusName(ColdbootStatus status)
{
    switch (status) {
    case COLDBOOT_STATUS_OK: return "OK";
    case COLDBOOT_STATUS_FAIL: return "FAIL";
    default: return "NA";
    }
}

static void DumpColdbootRecord(void)
{
    report("COLDBOOT_RECORD=BOOT_GENERATED_NOT_LIVE count=%lu overflow=%lu\r\n",
           (unsigned long)ColdbootRecord_Count(&s_coldboot_record),
           (unsigned long)ColdbootRecord_OverflowCount(&s_coldboot_record));
    for (uint32_t i = 0U; i < ColdbootRecord_Count(&s_coldboot_record); ++i) {
        ColdbootRecordEntry entry;
        if (ColdbootRecord_Get(&s_coldboot_record, i, &entry)) {
            report("COLDBOOT_ENTRY seq=%lu tick_ms=%lu stage=%s status=%s "
                   "d0=%lu d1=%lu d2=%lu\r\n",
                   (unsigned long)entry.sequence, (unsigned long)entry.tick_ms,
                   ColdbootStageName(entry.stage), ColdbootStatusName(entry.status),
                   (unsigned long)entry.detail0, (unsigned long)entry.detail1,
                   (unsigned long)entry.detail2);
        }
    }
}
#endif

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

static void stop_margin(void)
{
    HwI2c2BusState state;
    /* A blocking HAL call may return while its STOP is still in progress. */
    if (HwI2c2_GetBusState(&state) != HW_I2C2_OK) {
        HAL_Delay(1U);
    }
}

static HwI2c2Result read_register(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len)
{
    stop_margin();
#if defined(DESKSENSE_STEP2_ICM20608_READABLE_BUILD)
    const HwI2c2Result result = HwI2c2_ReadRegister(addr, reg, buf, len);
    if (result != HW_I2C2_OK) {
        ++read_errors;
    }
    return result;
#else
    return HwI2c2_ReadRegister(addr, reg, buf, len);
#endif
}

static HwI2c2Result write_register(uint8_t addr, uint8_t reg, const uint8_t *buf,
                                  uint16_t len)
{
    stop_margin();
    return HwI2c2_WriteRegister(addr, reg, buf, len);
}

#if !defined(DESKSENSE_STEP2_ICM20608_READABLE_BUILD)
static const char *raw_text(bool known, int16_t value, char buffer[7])
{
    if (!known) {
        return "NA";
    }
    (void)snprintf(buffer, 7U, "%d", (int)value);
    return buffer;
}

#endif

static const char *scaled_text(bool known, float value, char buffer[13])
{
    if (!known) {
        return "NA";
    }
    const long milli = (long)(value * 1000.0f + (value >= 0.0f ? 0.5f : -0.5f));
    const unsigned long magnitude = (unsigned long)(milli < 0L ? -milli : milli);
    (void)snprintf(buffer, 13U, "%s%lu.%03lu", milli < 0L ? "-" : "",
                   magnitude / 1000UL, magnitude % 1000UL);
    return buffer;
}

#if defined(DESKSENSE_STEP2_ICM20608_READABLE_BUILD)
static void report_window(const Icm20608Report *window)
{
    char scaled[11][13];
    const Icm20608Sample *s = &window->latest;
    const bool valid = window->latest_valid;
    const bool have_peaks = window->valid_samples != 0U;
    const unsigned long end_ms = (uint32_t)(window->start_ms + ICM20608_REPORT_MS);
    report("summary end_ms=%lu accel_g=(%s,%s,%s) gyro_dps=(%s,%s,%s) "
           "accel_mag_g=%s gyro_mag_dps=%s motion=%s "
           "peak_accel_g=%s peak_delta_g=%s peak_gyro_dps=%s event=%u motion_seen=%u "
           "valid=%u ok=%lu invalid=%lu comm_errors=%lu error=%s bus=%s\r\n",
           end_ms,
           scaled_text(valid, s->accel_g[0], scaled[0]),
           scaled_text(valid, s->accel_g[1], scaled[1]),
           scaled_text(valid, s->accel_g[2], scaled[2]),
           scaled_text(valid, s->gyro_dps[0], scaled[3]),
           scaled_text(valid, s->gyro_dps[1], scaled[4]),
           scaled_text(valid, s->gyro_dps[2], scaled[5]),
           scaled_text(valid, s->accel_mag_g, scaled[6]),
           scaled_text(valid, s->gyro_mag_dps, scaled[7]),
           valid ? (window->latest_motion ? "1" : "0") : "NA",
           scaled_text(have_peaks, window->peak_accel_g, scaled[8]),
           scaled_text(have_peaks, window->peak_accel_delta_g, scaled[9]),
           scaled_text(have_peaks, window->peak_gyro_dps, scaled[10]),
           (unsigned)window->event_seen, (unsigned)window->motion_seen, (unsigned)valid,
           (unsigned long)window->valid_samples, (unsigned long)window->invalid_samples,
           (unsigned long)window->comm_errors,
           window->last_error == ICM20608_OK ? "NONE" : Icm20608_ResultName(window->last_error),
           HwI2c2_ResultName(window->last_error_bus));
}
#else
static void report_sample(uint32_t seq, uint32_t tick, const Icm20608Sample *s,
                          Icm20608Result result, HwI2c2Result bus, bool motion)
{
    char raw[7][7], scaled[9][13];
    const bool valid = result == ICM20608_OK;
    report("seq=%lu uptime_ms=%lu valid=%u ax_raw=%s ay_raw=%s az_raw=%s "
           "gx_raw=%s gy_raw=%s gz_raw=%s temp_raw=%s ax_g=%s ay_g=%s az_g=%s "
           "gx_dps=%s gy_dps=%s gz_dps=%s die_c=%s accel_mag_g=%s gyro_mag_dps=%s "
           "motion=%s clipped=%u error=%s bus=%s\r\n",
           (unsigned long)seq, (unsigned long)tick, (unsigned)valid,
           raw_text(s->raw_available, s->accel_raw[0], raw[0]),
           raw_text(s->raw_available, s->accel_raw[1], raw[1]),
           raw_text(s->raw_available, s->accel_raw[2], raw[2]),
           raw_text(s->raw_available, s->gyro_raw[0], raw[3]),
           raw_text(s->raw_available, s->gyro_raw[1], raw[4]),
           raw_text(s->raw_available, s->gyro_raw[2], raw[5]),
           raw_text(s->raw_available, s->temp_raw, raw[6]),
           scaled_text(valid, s->accel_g[0], scaled[0]),
           scaled_text(valid, s->accel_g[1], scaled[1]),
           scaled_text(valid, s->accel_g[2], scaled[2]),
           scaled_text(valid, s->gyro_dps[0], scaled[3]),
           scaled_text(valid, s->gyro_dps[1], scaled[4]),
           scaled_text(valid, s->gyro_dps[2], scaled[5]),
           scaled_text(valid, s->die_temp_c, scaled[6]),
           scaled_text(valid, s->accel_mag_g, scaled[7]),
           scaled_text(valid, s->gyro_mag_dps, scaled[8]),
           valid ? (motion ? "1" : "0") : "NA", (unsigned)(result == ICM20608_CLIPPED),
           valid ? "NONE" : Icm20608_ResultName(result), HwI2c2_ResultName(bus));
}

#endif

int main(void)
{
    const Icm20608Port port = {read_register, write_register, HAL_Delay};
    Icm20608 sensor = {0};
    Icm20608Motion motion = {0};
    HwI2c2BusState state;
    bool attempted;
    HwI2c2Result bus;
    Icm20608Result result;
#if !defined(DESKSENSE_STEP2_ICM20608_READABLE_BUILD)
    uint32_t seq = 0U;
#endif
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
    uint32_t coldboot_next_dump_ms = 0U;
#endif

    if (HAL_Init() != HAL_OK) {
        stop();
    }
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
    ColdbootRecord_Init(&s_coldboot_record);
    (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                             COLDBOOT_RESET_CAUSE, COLDBOOT_STATUS_OK,
                             CaptureResetFlags(), 0U, 0U);
#endif
    BoardLed_Init();
    if (SystemClock_Config() != DESKSENSE_CLOCK_OK) {
        stop();
    }
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    if (HAL_InitTick(TICK_INT_PRIORITY) != HAL_OK || DiagnosticUart_Init() != HAL_OK) {
        stop();
    }
    report("DeskSense PHASE2-STEP2.5 ICM20608 diagnostic\r\nADDRESS=0x%02X\r\n",
           (unsigned)ICM20608_ADDRESS7);
    bus = HwI2c2_Init();
    report("I2C2_INIT=%s SCL=PF1 SDA=PF0 BUS_CLOCK_TARGET=%lu\r\n",
           HwI2c2_ResultName(bus), (unsigned long)HW_I2C2_CLOCK_HZ);
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
    (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                             COLDBOOT_I2C_INIT,
                             bus == HW_I2C2_OK ? COLDBOOT_STATUS_OK : COLDBOOT_STATUS_FAIL,
                             (uint32_t)bus, 0U, 0U);
#endif
    if (bus != HW_I2C2_OK) {
        stop();
    }
    HAL_Delay(ICM20608_POWER_SETTLE_MS);
    bus = HwI2c2_GetBusState(&state);
    report("I2C2_IDLE=%s scl_high=%u sda_high=%u busy=%u\r\n", HwI2c2_ResultName(bus),
           (unsigned)state.scl_high, (unsigned)state.sda_high, (unsigned)state.busy);
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
    (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                             COLDBOOT_I2C_IDLE,
                             bus == HW_I2C2_OK ? COLDBOOT_STATUS_OK : COLDBOOT_STATUS_FAIL,
                             state.scl_high ? 1U : 0U, state.sda_high ? 1U : 0U,
                             state.busy ? 1U : 0U);
#endif
    if (bus != HW_I2C2_OK) {
        HwI2c2Recovery recovery;
        const char *trigger = !state.scl_high ? "SCL_LOW" :
                              !state.sda_high ? "SDA_LOW" : "CONTROLLER_BUSY";
        bus = HwI2c2_RecoverBus(&recovery);
        report("I2C2_RECOVERY=%s trigger=%s cause=%s pulses=%u stop=%u "
               "scl_high=%u sda_high=%u busy=%u\r\n",
               bus != HW_I2C2_OK ? "FAILED" : recovery.attempted ? "OK" : "NOT_NEEDED",
               trigger, HwI2c2_ResultName(bus), recovery.pulses,
               (unsigned)recovery.stop_sent, (unsigned)recovery.after.scl_high,
               (unsigned)recovery.after.sda_high, (unsigned)recovery.after.busy);
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
        (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                                 COLDBOOT_I2C_RECOVERY,
                                 bus == HW_I2C2_OK ? COLDBOOT_STATUS_OK : COLDBOOT_STATUS_FAIL,
                                 recovery.pulses, recovery.stop_sent ? 1U : 0U,
                                 (uint32_t)bus);
#endif
        if (bus != HW_I2C2_OK) {
            stop();
        }
    }
    bus = HwI2c2_Probe(ICM20608_ADDRESS7, &attempted);
    report("PROBE=%s attempts=%u\r\n", bus == HW_I2C2_OK ? "ACK" : HwI2c2_ResultName(bus),
           (unsigned)attempted);
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
    (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                             COLDBOOT_ADDRESS_PROBE,
                             bus == HW_I2C2_OK ? COLDBOOT_STATUS_OK : COLDBOOT_STATUS_FAIL,
                             ICM20608_ADDRESS7, attempted ? 1U : 0U, (uint32_t)bus);
#endif
    if (bus != HW_I2C2_OK) {
        stop();
    }
    result = Icm20608_Init(&sensor, &port);
    if (sensor.id_read) {
        report("WHO_AM_I=0x%02X EXPECTED=0x%02X ID_CHECK=%s\r\n",
               (unsigned)sensor.who_am_i, (unsigned)ICM20608_EXPECTED_ID,
               sensor.who_am_i == ICM20608_EXPECTED_ID ? "PASS" : "FAIL");
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
        (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                                 COLDBOOT_WHO_AM_I,
                                 COLDBOOT_STATUS_OK, sensor.who_am_i,
                                 ICM20608_EXPECTED_ID, 0U);
        (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                                 COLDBOOT_ID_CHECK,
                                 sensor.who_am_i == ICM20608_EXPECTED_ID ?
                                     COLDBOOT_STATUS_OK : COLDBOOT_STATUS_FAIL,
                                 sensor.who_am_i, ICM20608_EXPECTED_ID, 0U);
#endif
    } else {
        report("WHO_AM_I=NA EXPECTED=0x%02X ID_CHECK=READ_FAILED\r\n",
               (unsigned)ICM20608_EXPECTED_ID);
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
        (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                                 COLDBOOT_WHO_AM_I, COLDBOOT_STATUS_FAIL,
                                 0U, ICM20608_EXPECTED_ID, (uint32_t)sensor.bus_result);
        (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                                 COLDBOOT_ID_CHECK, COLDBOOT_STATUS_FAIL,
                                 0U, ICM20608_EXPECTED_ID, (uint32_t)sensor.bus_result);
#endif
    }
    if (result != ICM20608_OK) {
        report("SENSOR_INIT=%s reg=0x%02X bus=%s\r\n", Icm20608_ResultName(result),
               (unsigned)sensor.last_reg, HwI2c2_ResultName(sensor.bus_result));
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
        (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                                 COLDBOOT_SENSOR_INIT, COLDBOOT_STATUS_FAIL,
                                 (uint32_t)result, sensor.last_reg,
                                 (uint32_t)sensor.bus_result);
#endif
        if (result == ICM20608_CONFIG_MISMATCH) {
            report("CONFIG_READBACK=0x%02X EXPECTED=0x%02X MASK=0x%02X\r\n",
                   (unsigned)sensor.readback, (unsigned)sensor.expected,
                   (unsigned)sensor.compare_mask);
        }
        stop();
    }
    report("SENSOR_INIT=OK ACCEL_RANGE_G=2 GYRO_RANGE_DPS=250 GYRO_DLPF=6 ACCEL_DLPF=6\r\n"
           "ODR_HZ=%lu POLL_MS=%lu\r\n", (unsigned long)ICM20608_ODR_HZ,
           (unsigned long)ICM20608_POLL_MS);
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
    (void)ColdbootRecord_Add(&s_coldboot_record, HAL_GetTick(),
                             COLDBOOT_SENSOR_READY, COLDBOOT_STATUS_OK,
                             2U, 250U, 100U);
    DumpColdbootRecord();
    coldboot_next_dump_ms = HAL_GetTick() + 30000U;
#endif
#if defined(DESKSENSE_STEP2_ICM20608_READABLE_BUILD)
    report("REPORT_MS=%lu MODE=SUMMARY\r\n", (unsigned long)ICM20608_REPORT_MS);
    Icm20608Report window = {.start_ms = HAL_GetTick()};
#endif
    for (;;) {
        Icm20608Sample sample;
        const uint32_t start = HAL_GetTick();
#if defined(DESKSENSE_STEP2_ICM20608_READABLE_BUILD)
        const bool previously_active = motion.active;
        read_errors = 0U;
#endif
        result = Icm20608_Read(&sensor, &sample);
        if (result == ICM20608_OK) {
            (void)Icm20608_UpdateMotion(&motion, &Icm20608_DefaultMotion,
                                       sample.accel_mag_g, sample.gyro_mag_dps);
        } else {
            motion = (Icm20608Motion){0};
        }
#if defined(DESKSENSE_STEP2_ICM20608_READABLE_BUILD)
        if (Icm20608Report_Due(&window, start)) {
            report_window(&window);
            Icm20608Report_StartNext(&window, start);
        }
#if defined(DESKSENSE_STEP2_ICM20608_COLDBOOT_BUILD)
        if ((int32_t)(HAL_GetTick() - coldboot_next_dump_ms) >= 0) {
            DumpColdbootRecord();
            coldboot_next_dump_ms = HAL_GetTick() + 30000U;
        }
#endif
        Icm20608Report_Add(&window, &sample, result, sensor.bus_result, read_errors,
                           motion.active, motion.active && !previously_active);
#else
        report_sample(++seq, HAL_GetTick(), &sample, result, sensor.bus_result, motion.active);
#endif
        const uint32_t elapsed = HAL_GetTick() - start;
        if (elapsed < ICM20608_POLL_MS) {
            HAL_Delay(ICM20608_POLL_MS - elapsed);
        }
    }
}

#else
typedef int desksense_step2_icm20608_disabled_t;
#endif
