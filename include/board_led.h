#ifndef DESKSENSE_BOARD_LED_H
#define DESKSENSE_BOARD_LED_H

#include <stdbool.h>
#include "stm32f4xx_hal.h"

void BoardLed_Init(void);
bool BoardLed_IsInitialized(void);
void BoardLed_SetRed(bool on);
void BoardLed_SetBlue(bool on);
void BoardLed_ToggleRed(void);
void BoardLed_ToggleBlue(void);
void BoardLed_ShowFatalFault(void);

#endif
