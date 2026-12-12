#include "diagnostic_uart.h"

#define DIAGNOSTIC_UART_TX_PIN GPIO_PIN_9
#define DIAGNOSTIC_UART_RX_PIN GPIO_PIN_10
#define DIAGNOSTIC_UART_PINS (DIAGNOSTIC_UART_TX_PIN | DIAGNOSTIC_UART_RX_PIN)

static UART_HandleTypeDef s_usart1;
static uint8_t s_usart1_initialized;

HAL_StatusTypeDef DiagnosticUart_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    if (s_usart1_initialized != 0U) {
        return HAL_OK;
    }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART1_CLK_ENABLE();

    gpio.Pin = DIAGNOSTIC_UART_PINS;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &gpio);

    s_usart1.Instance = USART1;
    s_usart1.Init.BaudRate = 115200U;
    s_usart1.Init.WordLength = UART_WORDLENGTH_8B;
    s_usart1.Init.StopBits = UART_STOPBITS_1;
    s_usart1.Init.Parity = UART_PARITY_NONE;
    s_usart1.Init.Mode = UART_MODE_TX_RX;
    s_usart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    s_usart1.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&s_usart1) != HAL_OK) {
        return HAL_ERROR;
    }

    s_usart1_initialized = 1U;
    return HAL_OK;
}

HAL_StatusTypeDef DiagnosticUart_Transmit(const uint8_t *data,
                                          uint16_t length)
{
    if ((s_usart1_initialized == 0U) ||
        ((data == 0) && (length != 0U)) ||
        (length > DIAGNOSTIC_UART_MAX_TX_BYTES)) {
        return HAL_ERROR;
    }

    if (length == 0U) {
        return HAL_OK;
    }

    return HAL_UART_Transmit(&s_usart1, (uint8_t *)data, length,
                             DIAGNOSTIC_UART_TX_TIMEOUT_MS);
}

bool DiagnosticUart_IsInitialized(void)
{
    return (s_usart1_initialized != 0U);
}
