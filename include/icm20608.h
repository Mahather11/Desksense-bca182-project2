#ifndef DESKSENSE_ICM20608_H
#define DESKSENSE_ICM20608_H

#include "hw_i2c2.h"

#define ICM20608_ADDRESS7 0x68U
#define ICM20608_EXPECTED_ID 0xAFU
#define ICM20608_POWER_SETTLE_MS 110U
#define ICM20608_ODR_HZ 100U
#define ICM20608_POLL_MS 100U
#define ICM20608_FRAME_BYTES 14U

typedef enum {
    ICM20608_OK = 0,
    ICM20608_INVALID_ARGUMENT,
    ICM20608_ID_MISMATCH,
    ICM20608_INIT_FAILED,
    ICM20608_CONFIG_MISMATCH,
    ICM20608_NOT_INITIALIZED,
    ICM20608_DATA_NOT_READY,
    ICM20608_FRAME_OVERRUN,
    ICM20608_COMMUNICATION_FAILURE,
    ICM20608_TIMEOUT,
    ICM20608_CLIPPED,
    ICM20608_BUDGET_EXHAUSTED,
    ICM20608_MUTEX_UNAVAILABLE
} Icm20608Result;

typedef struct {
#if defined(DESKSENSE_MOTION_TASK_BUILD)
    HwI2c2Result (*read)(void *context, uint8_t address, uint8_t reg,
                         uint8_t *data, uint16_t len);
    HwI2c2Result (*write)(void *context, uint8_t address, uint8_t reg,
                          const uint8_t *data, uint16_t len);
    bool (*delay_ms)(void *context, uint32_t ms);
    void *context;
    Icm20608Result (*begin)(void *context);
    void (*end)(void *context);
    bool (*reserve)(void *context, unsigned transfers);
#else
    HwI2c2Result (*read)(uint8_t address, uint8_t reg, uint8_t *data, uint16_t len);
    HwI2c2Result (*write)(uint8_t address, uint8_t reg, const uint8_t *data, uint16_t len);
    void (*delay_ms)(uint32_t ms);
#endif
} Icm20608Port;

typedef struct {
    Icm20608Port port;
    bool id_read;
    bool ready;
    uint8_t who_am_i;
    uint8_t last_reg;
    uint8_t readback;
    uint8_t expected;
    uint8_t compare_mask;
    HwI2c2Result bus_result;
} Icm20608;

typedef struct {
    bool raw_available;
    int16_t accel_raw[3];
    int16_t gyro_raw[3];
    int16_t temp_raw;
    float accel_g[3];
    float gyro_dps[3];
    float die_temp_c;
    float accel_mag_g;
    float gyro_mag_dps;
} Icm20608Sample;

typedef struct {
    float accel_enter_g, accel_exit_g;
    float gyro_enter_dps, gyro_exit_dps;
    uint8_t enter_samples, exit_samples;
} Icm20608MotionConfig;

typedef struct {
    bool active;
    uint8_t consecutive;
} Icm20608Motion;

extern const Icm20608MotionConfig Icm20608_DefaultMotion;

/* The caller supplies the power-up delay, and the isolated diagnostic owns
 * the bus. The integrated port brackets coherent register groups instead.
 * One init attempt. No write is issued unless the identity gate passes. */
Icm20608Result Icm20608_Init(Icm20608 *dev, const Icm20608Port *port);
Icm20608Result Icm20608_Read(Icm20608 *dev, Icm20608Sample *sample);

/* Pure decoder for the verified +/-2 g and +/-250 dps profile. */
Icm20608Result Icm20608_Decode(const uint8_t *frame, uint16_t len,
                              Icm20608Sample *sample);
float Icm20608_Magnitude(const float axis[3]);
/* Pass only a valid sample. Reset the state on acquisition gaps. */
bool Icm20608_UpdateMotion(Icm20608Motion *state, const Icm20608MotionConfig *cfg,
                           float accel_mag_g, float gyro_mag_dps);
const char *Icm20608_ResultName(Icm20608Result result);

#endif
