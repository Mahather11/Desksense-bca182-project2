/*
 * DeskSense HAL timebase on TIM6, separate from the FreeRTOS SysTick.
 *
 * Adapted from the STM32CubeF4 1.28.3 HAL timebase TIM template:
 * Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_timebase_tim_template.c
 * Copyright (c) 2017 STMicroelectronics. All rights reserved.
 * Distributed under the STM32CubeF4 license terms.
 *
 * TIM6 has no output-compare/PWM channels and is reserved for the HAL 1 ms
 * tick in this project. Other future peripherals must use another timer.
 */

#include "stm32f4xx_hal.h"

static TIM_HandleTypeDef s_hal_tick_timer;
static uint8_t s_hal_tick_initialized;

HAL_StatusTypeDef HAL_InitTick(uint32_t tick_priority)
{
    RCC_ClkInitTypeDef clock_config = {0};
    uint32_t flash_latency = 0U;
    uint32_t pclk1_hz;
    uint32_t tim6_clock_hz;

    if (tick_priority >= (1UL << __NVIC_PRIO_BITS)) {
        return HAL_ERROR;
    }

    HAL_RCC_GetClockConfig(&clock_config, &flash_latency);
    pclk1_hz = HAL_RCC_GetPCLK1Freq();
    tim6_clock_hz = (clock_config.APB1CLKDivider == RCC_HCLK_DIV1)
                        ? pclk1_hz
                        : (2U * pclk1_hz);

    if ((tim6_clock_hz < 1000000U) ||
        ((tim6_clock_hz % 1000000U) != 0U)) {
        return HAL_ERROR;
    }

    __HAL_RCC_TIM6_CLK_ENABLE();
    HAL_NVIC_DisableIRQ(TIM6_DAC_IRQn);

    if (s_hal_tick_initialized != 0U) {
        (void)HAL_TIM_Base_Stop_IT(&s_hal_tick_timer);
    }

    s_hal_tick_timer.Instance = TIM6;
    s_hal_tick_timer.Init.Prescaler = (tim6_clock_hz / 1000000U) - 1U;
    s_hal_tick_timer.Init.CounterMode = TIM_COUNTERMODE_UP;
    s_hal_tick_timer.Init.Period = 999U;
    s_hal_tick_timer.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    s_hal_tick_timer.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_Base_Init(&s_hal_tick_timer) != HAL_OK) {
        return HAL_ERROR;
    }

    __HAL_TIM_SET_COUNTER(&s_hal_tick_timer, 0U);
    __HAL_TIM_CLEAR_FLAG(&s_hal_tick_timer, TIM_FLAG_UPDATE);
    HAL_NVIC_SetPriority(TIM6_DAC_IRQn, tick_priority, 0U);
    HAL_NVIC_ClearPendingIRQ(TIM6_DAC_IRQn);
    uwTickPrio = tick_priority;
    s_hal_tick_initialized = 1U;

    if (HAL_TIM_Base_Start_IT(&s_hal_tick_timer) != HAL_OK) {
        HAL_NVIC_DisableIRQ(TIM6_DAC_IRQn);
        return HAL_ERROR;
    }

    HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);
    return HAL_OK;
}

void HAL_SuspendTick(void)
{
    if (s_hal_tick_initialized != 0U) {
        __HAL_TIM_DISABLE_IT(&s_hal_tick_timer, TIM_IT_UPDATE);
    }
}

void HAL_ResumeTick(void)
{
    if (s_hal_tick_initialized != 0U) {
        __HAL_TIM_ENABLE_IT(&s_hal_tick_timer, TIM_IT_UPDATE);
    }
}

void TIM6_DAC_IRQHandler(void)
{
    if ((__HAL_TIM_GET_FLAG(&s_hal_tick_timer, TIM_FLAG_UPDATE) != RESET) &&
        (__HAL_TIM_GET_IT_SOURCE(&s_hal_tick_timer, TIM_IT_UPDATE) != RESET)) {
        __HAL_TIM_CLEAR_IT(&s_hal_tick_timer, TIM_IT_UPDATE);
        HAL_IncTick();
    }
}
