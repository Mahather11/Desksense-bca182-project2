#if defined(DESKSENSE_STEP2_I2C2_PROBE_BUILD) || \
    defined(DESKSENSE_STEP2_AP3216C_BUILD) || \
    defined(DESKSENSE_STEP2_ICM20608_BUILD) || \
    defined(DESKSENSE_STEP2_INTEGRATED_BUILD)

#include "hw_i2c2.h"

#include <stddef.h>

#include "stm32f4xx_hal.h"

#define SCL_PIN GPIO_PIN_1
#define SDA_PIN GPIO_PIN_0

static I2C_HandleTypeDef s_i2c2;
static bool s_initialized;

HwI2c2Result HwI2c2_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    uint32_t pclk1 = HAL_RCC_GetPCLK1Freq();
    uint32_t freq = pclk1 / 1000000U;
    uint32_t ccr = pclk1 / (2U * HW_I2C2_CLOCK_HZ);

    if (s_initialized) {
        return HW_I2C2_OK;
    }
    if (pclk1 != HW_I2C2_PCLK1_HZ) {
        return HW_I2C2_CLOCK_MISMATCH;
    }
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_I2C2_CLK_ENABLE();
    gpio.Pin = SCL_PIN | SDA_PIN;
    gpio.Mode = GPIO_MODE_AF_OD;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF4_I2C2;
    HAL_GPIO_Init(GPIOF, &gpio);

    s_i2c2.Instance = I2C2;
    s_i2c2.Init.ClockSpeed = HW_I2C2_CLOCK_HZ;
    s_i2c2.Init.DutyCycle = I2C_DUTYCYCLE_2;
    s_i2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    s_i2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    s_i2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    s_i2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&s_i2c2) != HAL_OK) {
        __HAL_I2C_DISABLE(&s_i2c2);
        return HW_I2C2_INIT_FAILED;
    }
    if ((I2C2->CR2 & I2C_CR2_FREQ) != freq ||
        (I2C2->CCR & (I2C_CCR_FS | I2C_CCR_DUTY | I2C_CCR_CCR)) != ccr ||
        (I2C2->TRISE & I2C_TRISE_TRISE) != freq + 1U) {
        __HAL_I2C_DISABLE(&s_i2c2);
        return HW_I2C2_TIMING_MISMATCH;
    }
    s_initialized = true;
    return HW_I2C2_OK;
}

static HwI2c2Result sample_bus(HwI2c2BusState *state)
{
    state->scl_high = HAL_GPIO_ReadPin(GPIOF, SCL_PIN) == GPIO_PIN_SET;
    state->sda_high = HAL_GPIO_ReadPin(GPIOF, SDA_PIN) == GPIO_PIN_SET;
    state->busy = (HAL_I2C_GetState(&s_i2c2) != HAL_I2C_STATE_READY) ||
                  (__HAL_I2C_GET_FLAG(&s_i2c2, I2C_FLAG_BUSY) != RESET) ||
                  ((I2C2->CR1 & (I2C_CR1_START | I2C_CR1_STOP)) != 0U);
    if (!state->scl_high || !state->sda_high) {
        return HW_I2C2_LINES_LOW;
    }
    return state->busy ? HW_I2C2_BUSY : HW_I2C2_OK;
}

HwI2c2Result HwI2c2_GetBusState(HwI2c2BusState *state)
{
    if (state == NULL) {
        return HW_I2C2_INVALID_ARGUMENT;
    }
    if (!s_initialized) {
        *state = (HwI2c2BusState){0};
        return HW_I2C2_NOT_INITIALIZED;
    }
    return sample_bus(state);
}

/* UM10204 Rev 7.0 section 3.1.16, single-controller bus clear.
 * GPIO SET releases each open-drain output. Read IDR before trusting it. */
#define CLEAR_CLOCKS 9U
#define CLOCK_RELEASE_POLLS 5U
#define EDGE_SETTLE_MS 1U

static bool pin_high(uint16_t pin)
{
    return HAL_GPIO_ReadPin(GPIOF, pin) == GPIO_PIN_SET;
}

static bool wait_scl_high(void)
{
    for (unsigned i = 0U; i < CLOCK_RELEASE_POLLS && !pin_high(SCL_PIN); ++i) {
        HAL_Delay(EDGE_SETTLE_MS);
    }
    return pin_high(SCL_PIN);
}

static bool pull_scl_low(void)
{
    HAL_GPIO_WritePin(GPIOF, SCL_PIN, GPIO_PIN_RESET);
    HAL_Delay(EDGE_SETTLE_MS);
    return !pin_high(SCL_PIN);
}

static HwI2c2Result make_stop(void)
{
    if (!pull_scl_low()) {
        return HW_I2C2_RECOVERY_LINE_CONTROL;
    }
    HAL_GPIO_WritePin(GPIOF, SDA_PIN, GPIO_PIN_RESET);
    HAL_Delay(EDGE_SETTLE_MS);
    if (pin_high(SDA_PIN)) {
        return HW_I2C2_RECOVERY_LINE_CONTROL;
    }
    HAL_GPIO_WritePin(GPIOF, SCL_PIN, GPIO_PIN_SET);
    if (!wait_scl_high()) {
        return HW_I2C2_SCL_HELD_LOW;
    }
    HAL_Delay(EDGE_SETTLE_MS);
    if (!pin_high(SCL_PIN)) {
        return HW_I2C2_SCL_HELD_LOW;
    }
    HAL_GPIO_WritePin(GPIOF, SDA_PIN, GPIO_PIN_SET);
    HAL_Delay(EDGE_SETTLE_MS);
    if (!pin_high(SCL_PIN)) {
        return HW_I2C2_SCL_HELD_LOW;
    }
    return pin_high(SDA_PIN) ? HW_I2C2_OK : HW_I2C2_SDA_HELD_LOW;
}

static HwI2c2Result clear_lines(HwI2c2Recovery *recovery)
{
    if (!wait_scl_high()) {
        return HW_I2C2_SCL_HELD_LOW;
    }
    while (!pin_high(SDA_PIN) && recovery->pulses < CLEAR_CLOCKS) {
        if (!pull_scl_low()) {
            return HW_I2C2_RECOVERY_LINE_CONTROL;
        }
        HAL_GPIO_WritePin(GPIOF, SCL_PIN, GPIO_PIN_SET);
        if (!wait_scl_high()) {
            return HW_I2C2_SCL_HELD_LOW;
        }
        ++recovery->pulses;
        HAL_Delay(EDGE_SETTLE_MS);
        if (!pin_high(SCL_PIN)) {
            return HW_I2C2_SCL_HELD_LOW;
        }
    }
    if (!pin_high(SDA_PIN)) {
        return HW_I2C2_SDA_HELD_LOW;
    }
    if (recovery->pulses == 0U) {
        return HW_I2C2_OK;
    }
    const HwI2c2Result result = make_stop();
    recovery->stop_sent = result == HW_I2C2_OK;
    return result;
}

HwI2c2Result HwI2c2_RecoverBus(HwI2c2Recovery *recovery)
{
    if (recovery == NULL) {
        return HW_I2C2_INVALID_ARGUMENT;
    }
    *recovery = (HwI2c2Recovery){0};
    HwI2c2Result result = HwI2c2_GetBusState(&recovery->after);
    if (result != HW_I2C2_LINES_LOW && result != HW_I2C2_BUSY) {
        return result;
    }

    recovery->attempted = true;
    s_initialized = false;
    __HAL_I2C_DISABLE(&s_i2c2);
    /* Preload both latches before changing from AF open drain to GPIO. */
    HAL_GPIO_WritePin(GPIOF, SCL_PIN | SDA_PIN, GPIO_PIN_SET);
    GPIO_InitTypeDef gpio = {
        .Pin = SCL_PIN | SDA_PIN, .Mode = GPIO_MODE_OUTPUT_OD,
        .Pull = GPIO_NOPULL, .Speed = GPIO_SPEED_FREQ_LOW
    };
    HAL_GPIO_Init(GPIOF, &gpio);
    HAL_Delay(EDGE_SETTLE_MS);
    result = clear_lines(recovery);
    HAL_GPIO_WritePin(GPIOF, SCL_PIN | SDA_PIN, GPIO_PIN_SET);
    if (result == HW_I2C2_OK) {
        /* Reset only the I2C2 controller while its GPIOs are released. */
        __HAL_RCC_I2C2_FORCE_RESET();
        __HAL_RCC_I2C2_RELEASE_RESET();
        s_i2c2 = (I2C_HandleTypeDef){.Instance = I2C2};
        result = HwI2c2_Init();
    }

    HAL_Delay(EDGE_SETTLE_MS);
    const HwI2c2Result idle = sample_bus(&recovery->after);
    if (result == HW_I2C2_OK && idle != HW_I2C2_OK) {
        result = !recovery->after.scl_high ? HW_I2C2_SCL_HELD_LOW :
                 !recovery->after.sda_high ? HW_I2C2_SDA_HELD_LOW : HW_I2C2_BUSY;
    }
    if (result != HW_I2C2_OK) {
        __HAL_I2C_DISABLE(&s_i2c2);
        s_initialized = false;
    }
    return result;
}

static HwI2c2Result prepare(uint8_t address7, uint16_t *hal_address)
{
    HwI2c2BusState state;

    if (address7 < 0x08U || address7 > 0x77U) {
        return HW_I2C2_INVALID_ARGUMENT;
    }
    *hal_address = (uint16_t)address7 << 1;
    return HwI2c2_GetBusState(&state);
}

static HwI2c2Result interpret(HAL_StatusTypeDef status, bool probing)
{
    uint32_t error;
    uint32_t flags;

    /* HAL can return BUSY before replacing the previous ErrorCode. */
    if (status == HAL_BUSY) {
        return HW_I2C2_BUSY;
    }
    error = HAL_I2C_GetError(&s_i2c2);
    /* Blocking HAL paths can leave ARLO/BERR in SR1. Clear only these
     * observed flags with the documented write-zero operation. */
    flags = I2C2->SR1 & (I2C_SR1_ARLO | I2C_SR1_BERR);
    if (flags != 0U) {
        __HAL_I2C_CLEAR_FLAG(&s_i2c2, flags);
    }
    if ((flags & I2C_SR1_ARLO) || (error & HAL_I2C_ERROR_ARLO)) {
        return HW_I2C2_ARBITRATION_LOST;
    }
    /* ES0182 allows spurious BERR in controller mode during a transfer
     * that HAL completed successfully. */
    if (status == HAL_OK && error == HAL_I2C_ERROR_NONE) {
        return HW_I2C2_OK;
    }
    if ((flags & I2C_SR1_BERR) || (error & HAL_I2C_ERROR_BERR)) {
        return HW_I2C2_BUS_ERROR;
    }
    if (status == HAL_TIMEOUT ||
        (error & (HAL_I2C_ERROR_TIMEOUT | HAL_I2C_WRONG_START))) {
        return HW_I2C2_TIMEOUT;
    }
    if (status == HAL_ERROR && error == HAL_I2C_ERROR_AF) {
        return HW_I2C2_NACK;
    }
    /* IsDeviceReady discards AF and returns a bare HAL_ERROR for both
     * exhausted NACK and some address-phase timeouts. */
    return (probing && status == HAL_ERROR && error == HAL_I2C_ERROR_NONE)
           ? HW_I2C2_NOT_READY_OR_ERROR : HW_I2C2_TRANSFER_ERROR;
}

HwI2c2Result HwI2c2_Probe(uint8_t address7, bool *attempted)
{
    uint16_t address;
    HwI2c2Result result;

    if (attempted == NULL) {
        return HW_I2C2_INVALID_ARGUMENT;
    }
    *attempted = false;
    result = prepare(address7, &address);
    if (result != HW_I2C2_OK) {
        return result;
    }
    *attempted = true;
    return interpret(HAL_I2C_IsDeviceReady(&s_i2c2, address, 1U,
                                           HW_I2C2_PROBE_MS), true);
}

HwI2c2Result HwI2c2_Transmit(uint8_t address7, const uint8_t *data, uint16_t len)
{
    uint16_t address;
    HwI2c2Result result;

    if (data == NULL || len == 0U) {
        return HW_I2C2_INVALID_ARGUMENT;
    }
    result = prepare(address7, &address);
    if (result != HW_I2C2_OK) {
        return result;
    }
    return interpret(HAL_I2C_Master_Transmit(&s_i2c2, address, (uint8_t *)data,
                                             len, HW_I2C2_TRANSFER_MS), false);
}

HwI2c2Result HwI2c2_Receive(uint8_t address7, uint8_t *data, uint16_t len)
{
    uint16_t address;
    HwI2c2Result result;

    if (data == NULL || len == 0U) {
        return HW_I2C2_INVALID_ARGUMENT;
    }
    result = prepare(address7, &address);
    if (result != HW_I2C2_OK) {
        return result;
    }
    return interpret(HAL_I2C_Master_Receive(&s_i2c2, address, data,
                                            len, HW_I2C2_TRANSFER_MS), false);
}

HwI2c2Result HwI2c2_ReadRegister(uint8_t address7, uint8_t reg,
                                 uint8_t *data, uint16_t len)
{
    uint16_t address;
    HwI2c2Result result;

    if (data == NULL || len == 0U) {
        return HW_I2C2_INVALID_ARGUMENT;
    }
    result = prepare(address7, &address);
    if (result != HW_I2C2_OK) {
        return result;
    }
    return interpret(HAL_I2C_Mem_Read(&s_i2c2, address, reg, I2C_MEMADD_SIZE_8BIT,
                                      data, len, HW_I2C2_TRANSFER_MS), false);
}

HwI2c2Result HwI2c2_WriteRegister(uint8_t address7, uint8_t reg,
                                  const uint8_t *data, uint16_t len)
{
    uint16_t address;
    HwI2c2Result result;

    if (data == NULL || len == 0U) {
        return HW_I2C2_INVALID_ARGUMENT;
    }
    result = prepare(address7, &address);
    if (result != HW_I2C2_OK) {
        return result;
    }
    return interpret(HAL_I2C_Mem_Write(&s_i2c2, address, reg, I2C_MEMADD_SIZE_8BIT,
                                       (uint8_t *)data, len,
                                       HW_I2C2_TRANSFER_MS), false);
}

const char *HwI2c2_ResultName(HwI2c2Result result)
{
    switch (result) {
    case HW_I2C2_OK:                 return "OK";
    case HW_I2C2_INVALID_ARGUMENT:   return "INVALID_ARGUMENT";
    case HW_I2C2_NOT_INITIALIZED:    return "NOT_INITIALIZED";
    case HW_I2C2_CLOCK_MISMATCH:     return "CLOCK_MISMATCH";
    case HW_I2C2_INIT_FAILED:        return "INIT_FAILED";
    case HW_I2C2_TIMING_MISMATCH:    return "TIMING_MISMATCH";
    case HW_I2C2_LINES_LOW:          return "LINES_LOW";
    case HW_I2C2_BUSY:              return "BUSY";
    case HW_I2C2_TIMEOUT:           return "TIMEOUT";
    case HW_I2C2_NACK:              return "NACK";
    case HW_I2C2_NOT_READY_OR_ERROR: return "NOT_READY_OR_ERROR";
    case HW_I2C2_BUS_ERROR:          return "BUS_ERROR";
    case HW_I2C2_ARBITRATION_LOST:   return "ARBITRATION_LOST";
    case HW_I2C2_TRANSFER_ERROR:    return "TRANSFER_ERROR";
    case HW_I2C2_SCL_HELD_LOW:       return "SCL_HELD_LOW";
    case HW_I2C2_SDA_HELD_LOW:       return "SDA_HELD_LOW";
    case HW_I2C2_RECOVERY_LINE_CONTROL: return "LINE_CONTROL_FAILED";
    default:                        return "UNKNOWN";
    }
}

#else
typedef int desksense_hw_i2c2_disabled_t;
#endif
