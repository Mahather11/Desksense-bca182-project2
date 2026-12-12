/**
  ******************************************************************************
  * @file    stm32f4xx_hal_conf.h
  * @brief   Project-owned HAL configuration for DeskSense RT-Spark HW1.1.
  ******************************************************************************
  * This file adapts the STMicroelectronics STM32CubeF4 template for this
  * compile-only foundation project. It retains the module-selection,
  * oscillator, VDD, tick, cache, and assert configuration conventions.
  *
  * Template copyright (c) 2017 STMicroelectronics.
  * All rights reserved.
  *
  * Licensed by ST under terms in STM32CubeF4. The framework package is
  * installed in PlatformIO at framework-stm32cubef4 1.28.3.
  ******************************************************************************
  */

#ifndef STM32F4XX_HAL_CONF_H
#define STM32F4XX_HAL_CONF_H

#ifdef __cplusplus
extern "C" {
#endif

#define HAL_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED
#define HAL_TIM_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#if defined(DESKSENSE_STEP2_I2C2_PROBE_BUILD) || \
    defined(DESKSENSE_STEP2_AP3216C_BUILD) || \
    defined(DESKSENSE_STEP2_ICM20608_BUILD) || \
    defined(DESKSENSE_STEP2_INTEGRATED_BUILD)
#define HAL_I2C_MODULE_ENABLED
#define USE_HAL_I2C_REGISTER_CALLBACKS 0U
#endif

#ifndef HSE_VALUE
#define HSE_VALUE 8000000U
#endif

#ifndef HSE_STARTUP_TIMEOUT
#define HSE_STARTUP_TIMEOUT 100U
#endif

#ifndef HSI_VALUE
#define HSI_VALUE 16000000U
#endif

#ifndef LSI_VALUE
#define LSI_VALUE 32000U
#endif

#ifndef LSE_VALUE
#define LSE_VALUE 32768U
#endif

#ifndef LSE_STARTUP_TIMEOUT
#define LSE_STARTUP_TIMEOUT 5000U
#endif

#ifndef EXTERNAL_CLOCK_VALUE
#define EXTERNAL_CLOCK_VALUE 12288000U
#endif

#define VDD_VALUE 3300U
#define TICK_INT_PRIORITY 0x0FU
#define USE_RTOS 0U
#define PREFETCH_ENABLE 1U
#define INSTRUCTION_CACHE_ENABLE 1U
#define DATA_CACHE_ENABLE 1U

#define USE_HAL_REGISTER_CALLBACKS 0U

#ifndef assert_param
#define assert_param(expr) ((void)0U)
#endif

#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_cortex.h"
#include "stm32f4xx_hal_flash.h"
#include "stm32f4xx_hal_gpio.h"
#include "stm32f4xx_hal_dma.h"
#include "stm32f4xx_hal_uart.h"
#include "stm32f4xx_hal_tim.h"
#include "stm32f4xx_hal_pwr.h"
#include "stm32f4xx_hal_rcc.h"
#if defined(HAL_I2C_MODULE_ENABLED)
#include "stm32f4xx_hal_i2c.h"
#endif

#ifdef __cplusplus
}
#endif

#endif
