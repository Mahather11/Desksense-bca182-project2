#ifndef DESKSENSE_DIAGNOSTIC_UART_H
#define DESKSENSE_DIAGNOSTIC_UART_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f4xx_hal.h"

#define DIAGNOSTIC_UART_MAX_TX_BYTES 384U
#define DIAGNOSTIC_UART_TX_TIMEOUT_MS 50U

HAL_StatusTypeDef DiagnosticUart_Init(void);
HAL_StatusTypeDef DiagnosticUart_Transmit(const uint8_t *data,
                                          uint16_t length);
bool DiagnosticUart_IsInitialized(void);

#endif
