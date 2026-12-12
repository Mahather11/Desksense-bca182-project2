#include "stm32f4xx_hal.h"
#include "system_clock.h"

/*
 * 8 MHz HSE:
 * PLLM = 8  -> 1 MHz PLL input
 * PLLN = 336 -> 336 MHz VCO
 * PLLP = 2  -> 168 MHz SYSCLK
 * PLLQ = 7  -> 48 MHz USB/general 48 MHz clock
 *
 * AHB prescaler = 1: 168 MHz
 * APB1 prescaler = 4: 42 MHz
 * APB2 prescaler = 2: 84 MHz
 */

static void ConfigureFallbackHsiClock(void)
{
    RCC_ClkInitTypeDef clk_config = {0};
    RCC_OscInitTypeDef osc_config = {0};

    osc_config.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc_config.HSIState = RCC_HSI_ON;
    osc_config.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc_config.PLL.PLLState = RCC_PLL_NONE;

    if (HAL_RCC_OscConfig(&osc_config) == HAL_OK) {
        clk_config.ClockType =
            RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
            RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
        clk_config.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
        clk_config.AHBCLKDivider = RCC_SYSCLK_DIV1;
        clk_config.APB1CLKDivider = RCC_HCLK_DIV1;
        clk_config.APB2CLKDivider = RCC_HCLK_DIV1;

        if (HAL_RCC_ClockConfig(&clk_config, FLASH_LATENCY_0) == HAL_OK) {
            SystemCoreClockUpdate();
        }
    }
}

SystemClockStatus SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc_config = {0};
    RCC_ClkInitTypeDef clk_config = {0};

    if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK) {
        return DESKSENSE_CLOCK_FALLBACK_FAILED;
    }

    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    osc_config.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc_config.HSEState = RCC_HSE_ON;
    osc_config.PLL.PLLState = RCC_PLL_ON;
    osc_config.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc_config.PLL.PLLM = 8;
    osc_config.PLL.PLLN = 336;
    osc_config.PLL.PLLP = RCC_PLLP_DIV2;
    osc_config.PLL.PLLQ = 7;

    if (HAL_RCC_OscConfig(&osc_config) != HAL_OK) {
        ConfigureFallbackHsiClock();

        if (SystemCoreClock != HSI_VALUE) {
            return DESKSENSE_CLOCK_FALLBACK_FAILED;
        }
        return DESKSENSE_CLOCK_HSE_FAILED;
    }

    clk_config.ClockType =
        RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
        RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk_config.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk_config.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk_config.APB1CLKDivider = RCC_HCLK_DIV4;
    clk_config.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&clk_config, FLASH_LATENCY_5) != HAL_OK) {
        ConfigureFallbackHsiClock();

        if (SystemCoreClock != HSI_VALUE) {
            return DESKSENSE_CLOCK_FALLBACK_FAILED;
        }
        return DESKSENSE_CLOCK_HSE_FAILED;
    }

    SystemCoreClockUpdate();
    return DESKSENSE_CLOCK_OK;
}
