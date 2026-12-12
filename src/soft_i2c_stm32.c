#include "soft_i2c_stm32.h"

#include "stm32f4xx_hal.h"

static void SoftI2cStm32_SclLow(void *context)
{
    (void)context;
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_0, GPIO_PIN_RESET);
}

static void SoftI2cStm32_SclRelease(void *context)
{
    (void)context;
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_0, GPIO_PIN_SET);
}

static bool SoftI2cStm32_SclRead(void *context)
{
    (void)context;
    return HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_SET;
}

static void SoftI2cStm32_SdaLow(void *context)
{
    (void)context;
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_1, GPIO_PIN_RESET);
}

static void SoftI2cStm32_SdaRelease(void *context)
{
    (void)context;
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_1, GPIO_PIN_SET);
}

static bool SoftI2cStm32_SdaRead(void *context)
{
    (void)context;
    return HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_1) == GPIO_PIN_SET;
}

static uint32_t SoftI2cStm32_CyclesNow(void *context)
{
    (void)context;
    return DWT->CYCCNT;
}

static bool SoftI2cStm32_DelayCycles(void *context, uint32_t cycles)
{
    uint32_t start;
    uint32_t spins = 0U;
    uint32_t spin_limit;

    (void)context;
    start = DWT->CYCCNT;
    if (cycles > ((UINT32_MAX - 1024U) / 8U)) {
        spin_limit = UINT32_MAX;
    } else {
        spin_limit = (cycles * 8U) + 1024U;
    }

    while ((uint32_t)(DWT->CYCCNT - start) < cycles) {
        if (++spins > spin_limit) {
            return false;
        }
    }
    return true;
}

SoftI2c_Result SoftI2cStm32_Init(SoftI2c_Bus *bus)
{
    GPIO_InitTypeDef gpio = {0};
    SoftI2c_Port port;
    SoftI2c_Config config;
    uint32_t hclk_hz;
    uint32_t start;
    uint32_t attempt;

    if (bus == NULL) {
        return SOFT_I2C_INVALID_ARGUMENT;
    }

    hclk_hz = HAL_RCC_GetHCLKFreq();
    if ((hclk_hz == 0U) || ((hclk_hz % 1000000U) != 0U)) {
        return SOFT_I2C_TIMER_UNAVAILABLE;
    }

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    start = DWT->CYCCNT;
    for (attempt = 0U;
         (attempt < 1024U) && ((uint32_t)(DWT->CYCCNT - start) == 0U);
         ++attempt) {
        /* Bounded check that the counter is advancing. */
    }
    if (attempt == 1024U) {
        return SOFT_I2C_TIMER_UNAVAILABLE;
    }

    __HAL_RCC_GPIOE_CLK_ENABLE();

    /* Preload released levels before selecting open-drain output mode. */
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_0 | GPIO_PIN_1, GPIO_PIN_SET);
    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    gpio.Mode = GPIO_MODE_OUTPUT_OD;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOE, &gpio);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_0 | GPIO_PIN_1, GPIO_PIN_SET);

    port.context = NULL;
    port.scl_low = SoftI2cStm32_SclLow;
    port.scl_release = SoftI2cStm32_SclRelease;
    port.scl_read = SoftI2cStm32_SclRead;
    port.sda_low = SoftI2cStm32_SdaLow;
    port.sda_release = SoftI2cStm32_SdaRelease;
    port.sda_read = SoftI2cStm32_SdaRead;
    port.cycles_now = SoftI2cStm32_CyclesNow;
    port.delay_cycles = SoftI2cStm32_DelayCycles;

    config = SoftI2c_DefaultConfig(hclk_hz / 1000000U);
    return SoftI2c_Init(bus, &port, &config);
}
