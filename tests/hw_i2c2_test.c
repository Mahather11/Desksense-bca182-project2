#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hw_i2c2.h"
#include "i2c2_address_probe.h"
#include "stm32f4xx_hal.h"

I2C_TypeDef fake_i2c2;
GPIO_TypeDef fake_gpiof;
static unsigned checks;
static unsigned failures;
static unsigned gpio_clock, i2c_clock, gpio_inits, i2c_inits;
static uint32_t pclk = HW_I2C2_PCLK1_HZ;
static uint32_t handle_state = HAL_I2C_STATE_READY;
static uint16_t high_pins = GPIO_PIN_0 | GPIO_PIN_1;
static GPIO_InitTypeDef last_gpio;
static I2C_InitTypeDef last_init;
static HAL_StatusTypeDef init_status = HAL_OK;
static uint32_t fake_ccr = 210U;

typedef struct {
    HAL_StatusTypeDef status;
    uint32_t error;
    uint32_t flags;
    uint32_t cr1_after;
} Reply;

typedef struct {
    unsigned operation;
    uint16_t address, reg, width;
    uint32_t length, timeout;
    uint8_t *data;
} Call;

static Call calls[16];
static Reply replies[16];
static unsigned call_count, reply_count;

#define CHECK(expr) do { ++checks; if (!(expr)) { ++failures; \
    fprintf(stderr, "line %d: %s\n", __LINE__, #expr); } } while (0)

void Fake_EnableGpiof(void) { ++gpio_clock; }
void Fake_EnableI2c2(void) { ++i2c_clock; }
uint32_t HAL_RCC_GetPCLK1Freq(void) { return pclk; }

void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *gpio)
{
    if (port != GPIOF || !gpio_clock || !i2c_clock) { abort(); }
    last_gpio = *gpio;
    ++gpio_inits;
}

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin)
{
    if (port != GPIOF) { abort(); }
    return (pin & high_pins) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *handle)
{
    if (handle->Instance != I2C2 || gpio_inits == 0U) { abort(); }
    last_init = handle->Init;
    ++i2c_inits;
    I2C2->CR1 = I2C_CR1_PE;
    I2C2->CR2 = 42U;
    I2C2->CCR = fake_ccr;
    I2C2->TRISE = 43U;
    return init_status;
}
uint32_t HAL_I2C_GetState(I2C_HandleTypeDef *h) { (void)h; return handle_state; }
uint32_t HAL_I2C_GetError(I2C_HandleTypeDef *h) { return h->ErrorCode; }

static HAL_StatusTypeDef respond(I2C_HandleTypeDef *h, Call call)
{
    if (call_count >= reply_count || h->Instance != I2C2) { abort(); }
    Reply reply = replies[call_count];
    calls[call_count++] = call;
    h->ErrorCode = reply.error;
    I2C2->SR1 |= reply.flags;
    I2C2->CR1 |= reply.cr1_after;
    return reply.status;
}

HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *h, uint16_t a,
                                       uint32_t trials, uint32_t ms)
{
    return respond(h, (Call){0U, a, 0U, 0U, trials, ms, NULL});
}
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *h, uint16_t a,
                                         uint8_t *p, uint16_t n, uint32_t ms)
{
    return respond(h, (Call){1U, a, 0U, 0U, n, ms, p});
}
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *h, uint16_t a,
                                        uint8_t *p, uint16_t n, uint32_t ms)
{
    return respond(h, (Call){2U, a, 0U, 0U, n, ms, p});
}
HAL_StatusTypeDef HAL_I2C_Mem_Read(I2C_HandleTypeDef *h, uint16_t a, uint16_t reg,
                                  uint16_t width, uint8_t *p, uint16_t n, uint32_t ms)
{
    return respond(h, (Call){3U, a, reg, width, n, ms, p});
}
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *h, uint16_t a, uint16_t reg,
                                   uint16_t width, uint8_t *p, uint16_t n, uint32_t ms)
{
    return respond(h, (Call){4U, a, reg, width, n, ms, p});
}

static void script(const Reply *sequence, unsigned count)
{
    if (count > sizeof replies / sizeof replies[0]) { abort(); }
    memcpy(replies, sequence, count * sizeof *sequence);
    call_count = 0U;
    reply_count = count;
}

static void test_init(void)
{
    HwI2c2BusState state = {true, true, true};
    bool attempted = true;
    CHECK(HwI2c2_GetBusState(NULL) == HW_I2C2_INVALID_ARGUMENT);
    CHECK(HwI2c2_GetBusState(&state) == HW_I2C2_NOT_INITIALIZED);
    CHECK(!state.scl_high && !state.sda_high && !state.busy);
    CHECK(HwI2c2_Probe(0x1EU, &attempted) == HW_I2C2_NOT_INITIALIZED && !attempted);
    pclk = 16000000U;
    CHECK(HwI2c2_Init() == HW_I2C2_CLOCK_MISMATCH);
    CHECK(gpio_clock == 0U && i2c_clock == 0U);
    pclk = HW_I2C2_PCLK1_HZ;
    init_status = HAL_ERROR;
    CHECK(HwI2c2_Init() == HW_I2C2_INIT_FAILED && I2C2->CR1 == 0U);
    init_status = HAL_OK;
    fake_ccr = 211U;
    CHECK(HwI2c2_Init() == HW_I2C2_TIMING_MISMATCH && I2C2->CR1 == 0U);
    fake_ccr = 210U;
    CHECK(HwI2c2_Init() == HW_I2C2_OK);
    CHECK(HwI2c2_Init() == HW_I2C2_OK && i2c_inits == 3U);
    CHECK(last_gpio.Pin == (GPIO_PIN_0 | GPIO_PIN_1));
    CHECK(last_gpio.Mode == GPIO_MODE_AF_OD && last_gpio.Alternate == GPIO_AF4_I2C2);
    CHECK(last_gpio.Pull == GPIO_NOPULL && last_gpio.Speed == GPIO_SPEED_FREQ_LOW);
    CHECK(last_init.ClockSpeed == 100000U && last_init.AddressingMode == I2C_ADDRESSINGMODE_7BIT);
    CHECK(HwI2c2_GetBusState(&state) == HW_I2C2_OK);
    CHECK(state.scl_high && state.sda_high && !state.busy);
}

static void test_validation(void)
{
    uint8_t sample = 0U;
    bool attempted;
    CHECK(HwI2c2_Probe(0x1EU, NULL) == HW_I2C2_INVALID_ARGUMENT);
    CHECK(HwI2c2_Probe(0x07U, &attempted) == HW_I2C2_INVALID_ARGUMENT && !attempted);
    CHECK(HwI2c2_Probe(0x78U, &attempted) == HW_I2C2_INVALID_ARGUMENT && !attempted);
    CHECK(HwI2c2_Probe(0x80U, &attempted) == HW_I2C2_INVALID_ARGUMENT && !attempted);
    CHECK(HwI2c2_Transmit(0x1EU, NULL, 1U) == HW_I2C2_INVALID_ARGUMENT);
    CHECK(HwI2c2_Receive(0x1EU, &sample, 0U) == HW_I2C2_INVALID_ARGUMENT);
    CHECK(HwI2c2_ReadRegister(0x1EU, 0U, NULL, 1U) == HW_I2C2_INVALID_ARGUMENT);
    CHECK(HwI2c2_WriteRegister(0x1EU, 0U, &sample, 0U) == HW_I2C2_INVALID_ARGUMENT);
    CHECK(HwI2c2_Transmit(0x80U, &sample, 1U) == HW_I2C2_INVALID_ARGUMENT);
    high_pins = GPIO_PIN_1;
    CHECK(HwI2c2_Probe(0x1EU, &attempted) == HW_I2C2_LINES_LOW && !attempted);
    high_pins = GPIO_PIN_0 | GPIO_PIN_1;
    I2C2->SR2 = I2C_FLAG_BUSY;
    CHECK(HwI2c2_Probe(0x1EU, &attempted) == HW_I2C2_BUSY && !attempted);
    I2C2->SR2 = 0U;
    handle_state = 0U;
    CHECK(HwI2c2_Probe(0x1EU, &attempted) == HW_I2C2_BUSY && !attempted);
    handle_state = HAL_I2C_STATE_READY;
    CHECK(call_count == 0U);
}

static void test_transfers(void)
{
    uint8_t bytes[2] = {1U, 2U};
    const Reply plan[] = {
        {HAL_OK, 0U, I2C_SR1_BERR, 0U}, {HAL_OK, 0U, 0U, 0U},
        {HAL_OK, 0U, 0U, 0U}, {HAL_OK, 0U, 0U, 0U},
        {HAL_ERROR, HAL_I2C_ERROR_AF, 0U, 0U},
        {HAL_ERROR, HAL_I2C_ERROR_TIMEOUT, 0U, 0U},
        {HAL_BUSY, HAL_I2C_ERROR_AF, 0U, 0U},
        {HAL_ERROR, 0U, I2C_SR1_BERR, 0U},
        {HAL_ERROR, 0U, I2C_SR1_ARLO, 0U},
        {HAL_ERROR, HAL_I2C_ERROR_AF | HAL_I2C_ERROR_BERR, 0U, 0U},
        {HAL_ERROR, 0U, 0U, 0U}
    };
    script(plan, sizeof plan / sizeof plan[0]);
    CHECK(HwI2c2_Transmit(0x1EU, bytes, 2U) == HW_I2C2_OK);
    CHECK(I2C2->SR1 == 0U);
    CHECK(HwI2c2_Receive(0x68U, bytes, 2U) == HW_I2C2_OK);
    CHECK(HwI2c2_ReadRegister(0x10U, 0x23U, bytes, 2U) == HW_I2C2_OK);
    CHECK(HwI2c2_WriteRegister(0x68U, 0x19U, bytes, 2U) == HW_I2C2_OK);
    CHECK(calls[0].address == 0x3CU && calls[1].address == 0xD0U);
    CHECK(calls[2].address == 0x20U && calls[3].address == 0xD0U);
    CHECK(calls[2].reg == 0x23U && calls[3].reg == 0x19U);
    CHECK(calls[2].width == I2C_MEMADD_SIZE_8BIT && calls[3].width == I2C_MEMADD_SIZE_8BIT);
    for (unsigned i = 0U; i < 4U; ++i) {
        CHECK(calls[i].operation == i + 1U && calls[i].data == bytes &&
              calls[i].length == 2U && calls[i].timeout == HW_I2C2_TRANSFER_MS);
    }
    CHECK(HwI2c2_Transmit(0x1EU, bytes, 1U) == HW_I2C2_NACK);
    CHECK(HwI2c2_Receive(0x1EU, bytes, 1U) == HW_I2C2_TIMEOUT);
    CHECK(HwI2c2_ReadRegister(0x1EU, 0U, bytes, 1U) == HW_I2C2_BUSY);
    CHECK(HwI2c2_WriteRegister(0x1EU, 0U, bytes, 1U) == HW_I2C2_BUS_ERROR);
    CHECK(HwI2c2_Transmit(0x1EU, bytes, 1U) == HW_I2C2_ARBITRATION_LOST);
    CHECK(I2C2->SR1 == 0U);
    CHECK(HwI2c2_Transmit(0x1EU, bytes, 1U) == HW_I2C2_BUS_ERROR);
    CHECK(HwI2c2_Transmit(0x1EU, bytes, 1U) == HW_I2C2_TRANSFER_ERROR);
    CHECK(call_count == reply_count);
}

static void test_sweep(void)
{
    const Reply plan[] = {
        {HAL_ERROR, 0U, 0U, 0U}, {HAL_ERROR, 0U, 0U, 0U},
        {HAL_ERROR, HAL_I2C_ERROR_AF, 0U, 0U}, {HAL_OK, 0U, 0U, 0U},
        {HAL_TIMEOUT, HAL_I2C_WRONG_START, 0U, 0U}
    };
    const uint16_t addresses[] = {0x3CU, 0x3CU, 0xD0U, 0xD0U, 0x20U};
    script(plan, sizeof plan / sizeof plan[0]);
    I2c2ProbeReport report = I2c2Probe_Run();
    CHECK(report.attempted == 3U && report.ack == 1U &&
          report.failed == 2U && report.skipped == 0U);
    CHECK(strcmp(report.entries[0].candidate, "AP3216C") == 0);
    CHECK(report.entries[0].attempts == 2U && report.entries[0].result == HW_I2C2_NOT_READY_OR_ERROR);
    CHECK(strcmp(report.entries[1].candidate, "ICM20608-G") == 0);
    CHECK(report.entries[1].attempts == 2U && report.entries[1].result == HW_I2C2_OK);
    CHECK(strcmp(report.entries[2].candidate, "ES8388") == 0);
    CHECK(report.entries[2].attempts == 1U && report.entries[2].result == HW_I2C2_TIMEOUT);
    CHECK(call_count == 5U);
    for (unsigned i = 0U; i < 5U; ++i) {
        CHECK(calls[i].address == addresses[i] && calls[i].length == 1U &&
              calls[i].operation == 0U && calls[i].timeout == HW_I2C2_PROBE_MS);
    }

    const Reply blocked[] = {{HAL_TIMEOUT, HAL_I2C_WRONG_START, 0U, I2C_CR1_START}};
    script(blocked, 1U);
    report = I2c2Probe_Run();
    CHECK(report.attempted == 1U && report.ack == 0U &&
          report.failed == 1U && report.skipped == 2U);
    CHECK(report.entries[1].attempts == 0U && report.entries[1].result == HW_I2C2_BUSY);
    CHECK(report.entries[2].attempts == 0U && report.entries[2].result == HW_I2C2_BUSY);
    CHECK(call_count == 1U);
    I2C2->CR1 &= ~I2C_CR1_START;
}

int main(void)
{
    test_init();
    test_validation();
    test_transfers();
    test_sweep();
    if (failures == 0U) {
        printf("hw_i2c2: %u checks passed\n", checks);
    }
    return failures == 0U ? EXIT_SUCCESS : EXIT_FAILURE;
}
