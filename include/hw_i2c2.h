#ifndef DESKSENSE_HW_I2C2_H
#define DESKSENSE_HW_I2C2_H

#include <stdbool.h>
#include <stdint.h>

#define HW_I2C2_CLOCK_HZ        100000U
#define HW_I2C2_PCLK1_HZ      42000000U
#define HW_I2C2_PROBE_MS            10U
#define HW_I2C2_TRANSFER_MS         20U

/* All calls require one owner in task or main context, with the HAL tick
 * running. Device addresses are seven-bit unicast addresses (0x08..0x77). */
typedef enum {
    HW_I2C2_OK = 0,
    HW_I2C2_INVALID_ARGUMENT,
    HW_I2C2_NOT_INITIALIZED,
    HW_I2C2_CLOCK_MISMATCH,
    HW_I2C2_INIT_FAILED,
    HW_I2C2_TIMING_MISMATCH,
    HW_I2C2_LINES_LOW,
    HW_I2C2_BUSY,
    HW_I2C2_TIMEOUT,
    HW_I2C2_NACK,
    HW_I2C2_NOT_READY_OR_ERROR,
    HW_I2C2_BUS_ERROR,
    HW_I2C2_ARBITRATION_LOST,
    HW_I2C2_TRANSFER_ERROR,
    HW_I2C2_SCL_HELD_LOW,
    HW_I2C2_SDA_HELD_LOW,
    HW_I2C2_RECOVERY_LINE_CONTROL
} HwI2c2Result;

typedef struct {
    bool scl_high;
    bool sda_high;
    bool busy;
} HwI2c2BusState;

typedef struct {
    HwI2c2BusState after;
    unsigned pulses;
    bool attempted;
    bool stop_sent;
} HwI2c2Recovery;

HwI2c2Result HwI2c2_Init(void);
/* Startup only, after Init. Caller owns the single-controller bus with
 * no active transfer, IRQ or DMA. A failed attempt leaves I2C2 disabled. */
HwI2c2Result HwI2c2_RecoverBus(HwI2c2Recovery *recovery);
HwI2c2Result HwI2c2_GetBusState(HwI2c2BusState *state);
/* One address-only HAL trial. attempted is true if the HAL call was made. */
HwI2c2Result HwI2c2_Probe(uint8_t address7, bool *attempted);
HwI2c2Result HwI2c2_Transmit(uint8_t address7, const uint8_t *data, uint16_t len);
HwI2c2Result HwI2c2_Receive(uint8_t address7, uint8_t *data, uint16_t len);
/* Register operations use an 8-bit register index. */
HwI2c2Result HwI2c2_ReadRegister(uint8_t address7, uint8_t reg,
                                 uint8_t *data, uint16_t len);
HwI2c2Result HwI2c2_WriteRegister(uint8_t address7, uint8_t reg,
                                  const uint8_t *data, uint16_t len);
const char *HwI2c2_ResultName(HwI2c2Result result);

#endif
