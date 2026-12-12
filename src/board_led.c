#include "board_led.h"

#define BOARD_LED_RED_PIN  GPIO_PIN_12
#define BOARD_LED_BLUE_PIN GPIO_PIN_11
#define BOARD_LED_PINS     (BOARD_LED_RED_PIN | BOARD_LED_BLUE_PIN)

static uint8_t s_board_led_initialized;

void BoardLed_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOF_CLK_ENABLE();

    /* Preload both active-low outputs to OFF before switching pin modes. */
    HAL_GPIO_WritePin(GPIOF, BOARD_LED_PINS, GPIO_PIN_SET);

    gpio.Pin = BOARD_LED_PINS;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOF, &gpio);

    s_board_led_initialized = 1U;
}

bool BoardLed_IsInitialized(void)
{
    return (s_board_led_initialized != 0U);
}

void BoardLed_SetRed(bool on)
{
    HAL_GPIO_WritePin(GPIOF, BOARD_LED_RED_PIN,
                      on ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void BoardLed_SetBlue(bool on)
{
    HAL_GPIO_WritePin(GPIOF, BOARD_LED_BLUE_PIN,
                      on ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void BoardLed_ToggleRed(void)
{
    HAL_GPIO_TogglePin(GPIOF, BOARD_LED_RED_PIN);
}

void BoardLed_ToggleBlue(void)
{
    HAL_GPIO_TogglePin(GPIOF, BOARD_LED_BLUE_PIN);
}

void BoardLed_ShowFatalFault(void)
{
    if (s_board_led_initialized != 0U) {
        /* Red ON and blue OFF, written together without a blocking call. */
        GPIOF->BSRR = ((uint32_t)BOARD_LED_RED_PIN << 16U) |
                      (uint32_t)BOARD_LED_BLUE_PIN;
    }
}
