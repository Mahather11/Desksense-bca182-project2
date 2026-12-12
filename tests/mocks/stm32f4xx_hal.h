#ifndef DESKSENSE_TEST_STM32F4XX_HAL_H
#define DESKSENSE_TEST_STM32F4XX_HAL_H

#include <stdint.h>

/* Minimal fake used only with -I tests/mocks. Model the HAL boundary and
 * state transitions needed by the tests, not the peripheral waveform. */
typedef enum { HAL_OK, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;
typedef enum { GPIO_PIN_RESET, GPIO_PIN_SET } GPIO_PinState;
typedef struct { uint32_t unused; } GPIO_TypeDef;
typedef struct { uint32_t Pin, Mode, Pull, Speed, Alternate; } GPIO_InitTypeDef;
typedef struct { uint32_t CR1, CR2, CCR, TRISE, SR1, SR2; } I2C_TypeDef;
typedef struct {
    uint32_t ClockSpeed, DutyCycle, AddressingMode, DualAddressMode,
             GeneralCallMode, NoStretchMode;
} I2C_InitTypeDef;
typedef struct {
    I2C_TypeDef *Instance;
    I2C_InitTypeDef Init;
    uint32_t State, ErrorCode;
} I2C_HandleTypeDef;

extern I2C_TypeDef fake_i2c2;
extern GPIO_TypeDef fake_gpiof;
#define I2C2 (&fake_i2c2)
#define GPIOF (&fake_gpiof)
#define GPIO_PIN_0 1U
#define GPIO_PIN_1 2U
#define GPIO_MODE_AF_OD 18U
#define GPIO_MODE_OUTPUT_OD 17U
#define GPIO_NOPULL 0U
#define GPIO_SPEED_FREQ_LOW 0U
#define GPIO_AF4_I2C2 4U
#define I2C_DUTYCYCLE_2 0U
#define I2C_ADDRESSINGMODE_7BIT 0x4000U
#define I2C_DUALADDRESS_DISABLE 0U
#define I2C_GENERALCALL_DISABLE 0U
#define I2C_NOSTRETCH_DISABLE 0U
#define I2C_MEMADD_SIZE_8BIT 1U
#define I2C_CR1_PE 1U
#define I2C_CR1_START 0x100U
#define I2C_CR1_STOP 0x200U
#define I2C_CR2_FREQ 63U
#define I2C_CCR_FS 0x8000U
#define I2C_CCR_DUTY 0x4000U
#define I2C_CCR_CCR 0xFFFU
#define I2C_TRISE_TRISE 63U
#define I2C_SR1_ARLO 0x200U
#define I2C_SR1_BERR 0x100U
#define I2C_FLAG_BUSY 2U /* mock uses the SR2 mask directly */
#define RESET 0U
#define HAL_I2C_STATE_READY 0x20U
#define HAL_I2C_ERROR_NONE 0U
#define HAL_I2C_ERROR_BERR 1U
#define HAL_I2C_ERROR_ARLO 2U
#define HAL_I2C_ERROR_AF 4U
#define HAL_I2C_ERROR_TIMEOUT 0x20U
#define HAL_I2C_WRONG_START 0x200U

void Fake_EnableGpiof(void);
void Fake_EnableI2c2(void);
void Fake_ForceResetI2c2(void);
void Fake_ReleaseResetI2c2(void);
#define __HAL_RCC_GPIOF_CLK_ENABLE() Fake_EnableGpiof()
#define __HAL_RCC_I2C2_CLK_ENABLE() Fake_EnableI2c2()
#define __HAL_RCC_I2C2_FORCE_RESET() Fake_ForceResetI2c2()
#define __HAL_RCC_I2C2_RELEASE_RESET() Fake_ReleaseResetI2c2()
#define __HAL_I2C_DISABLE(h) ((h)->Instance->CR1 &= ~I2C_CR1_PE)
#define __HAL_I2C_GET_FLAG(h, flag) ((h)->Instance->SR2 & (flag))
#define __HAL_I2C_CLEAR_FLAG(h, flags) ((h)->Instance->SR1 &= ~(flags))

uint32_t __get_IPSR(void);
uint32_t HAL_RCC_GetPCLK1Freq(void);
void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *gpio);
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin);
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState value);
void HAL_Delay(uint32_t ms);
HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *handle);
uint32_t HAL_I2C_GetState(I2C_HandleTypeDef *handle);
uint32_t HAL_I2C_GetError(I2C_HandleTypeDef *handle);
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *handle,
                                       uint16_t a, uint32_t n, uint32_t ms);
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *handle,
                                         uint16_t a, uint8_t *p, uint16_t n, uint32_t ms);
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *handle,
                                        uint16_t a, uint8_t *p, uint16_t n, uint32_t ms);
HAL_StatusTypeDef HAL_I2C_Mem_Read(I2C_HandleTypeDef *handle, uint16_t a, uint16_t reg,
                                  uint16_t width, uint8_t *p, uint16_t n, uint32_t ms);
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *handle, uint16_t a, uint16_t reg,
                                   uint16_t width, uint8_t *p, uint16_t n, uint32_t ms);
#endif
