# Step 2.5A ICM20608-G candidate design

## Scope and connections

The onboard six-axis MEMS candidate measures specific force and angular rate along three sensor axes. Stationary specific force has a magnitude near 1 g. Stationary angular rates should be near zero, with bias and noise. The project uses the raw sensor axes until physical orientation is checked.

DeskSense uses hardware I2C2 on PF1 SCL and PF0 SDA, AF4 open-drain, at a 100 kHz target. DS-000081 §3.3.3 lists seven-bit addresses 0x68 and 0x69 for AD0 low and high. The existing Step 2.3 capture shows an ACK at 0x68. The driver uses 0x68 only. The shared I2C2 adapter shifts it once for HAL (0xD0). AP3216C at 0x1E and ES8388 at 0x10 share the bus. PG12 is the documented IMU interrupt connection. The diagnostic configures neither PG12 nor its STM32 EXTI line. [Project pin mapping](PIN_MAPPING.md) · [Address evidence](../verification/PHASE2_STEP2.3_FINAL_REPORT.md)

## Manufacturer references

- TDK InvenSense [RM-000030, printed Rev. 1.0](https://invensense.tdk.com/wp-content/uploads/2015/03/RM-000030-v1.0.pdf), p. 5 reset map, §§3.6–3.11 pp. 8–11 for dividers, filter and range controls, §§3.13–3.17 pp. 14–15 for FIFO and event controls, §§3.18–3.20 pp. 16–17 for sample words, §§3.23–3.28 pp. 18–21 for interface, power and identity.
- TDK InvenSense [DS-000081](https://product.tdk.com/system/files/dam/doc/product/sensor/mortion-inertial/imu/data_sheet/ds-000081-v1.01.pdf), §§3.1–3.3 pp. 7–11 for scale, bias, settling and I2C address, §5 p. 24 for sources of interrupt events, and §6.3 p. 27 for I2C sequential reads. The official URL ends in `v1.01`. The readable manufacturer pages are marked Rev. 1.0. Direct PDF retrieval was unavailable during this review. Indexed manufacturer pages and readable mirrors were used to check the register and product specifications. [Printed DS revision and timing table](https://www.alldatasheet.net/html-marking/1137950/TDK/ICM-20608-G/796/11/ICM-20608-G.html)
- [TDK part listing](https://product.tdk.com/en/search/sensor/mortion-inertial/imu/info?part_no=ICM-20608-G) and the [Spark-1 BSP project index](https://github.com/RT-Thread-Studio/sdk-bsp-stm32f407-spark) provide part and board context. The driver is original. The BSP contributes no code or pins.

## Identification and register configuration

Start the existing clocks, TIM6 timebase, USART1 and I2C2. Allow 110 ms before sensor traffic, covering the specification's 100 ms maximum register startup from power-up. Verify idle and probe 0x68 once. Read one byte from 0x75 and require 0xAF before any register configuration write. A failed read or different value stops initialization. A match supports the selected register map. Physical variant identification still requires the part marking or a board record.

All addresses are 8-bit register indices. The table gives the masks used for readback. For feature guards they include only the fields relevant to this diagnostic.

| Register | Hex | Access, reset | Configuration or use |
|---|---:|---|---|
| SMPLRT_DIV | 19 | R/W, 00 | Write 09, mask FF. |
| CONFIG | 1A | R/W, 00 | Write 06, mask 7F. Gyro DLPF = 6, FSYNC selection inactive. |
| GYRO_CONFIG | 1B | R/W, 00 | Write 00, mask FB. Filtered path, ±250 degrees/s, self-test off. |
| ACCEL_CONFIG | 1C | R/W, 00 | Write 00, mask F8. ±2 g, self-test off. |
| ACCEL_CONFIG2 | 1D | R/W, 00 | Write 06, mask 3F. Filtered path, accel DLPF = 6. |
| LP_MODE_CFG | 1E | R/W, 00 | Check bit 7 clear before writes. |
| FIFO_EN | 23 | R/W, 00 | Check mask F8 clear before writes. |
| INT_PIN_CFG | 37 | R/W, 00 | Check mask 14 clear. Only status reads clear data-ready and FSYNC mode is inactive. |
| INT_ENABLE | 38 | R/W, 00 | Check other event sources clear (mask F4). Write 01 with mask F5 to use the documented data-ready event. A retained bit 0 is allowed on restart. |
| INT_STATUS | 3A | Read to clear, 00 | Poll bit 0 and clear it by reading the register. |
| ACCEL_XOUT_H through ACCEL_ZOUT_L | 3B–40 | RO, 00 | Three signed words, high byte first. |
| TEMP_OUT_H through TEMP_OUT_L | 41–42 | RO, 00 | Signed die temperature word. |
| GYRO_XOUT_H through GYRO_ZOUT_L | 43–48 | RO, 00 | Three signed words, high byte first. |
| USER_CTRL | 6A | R/W, 00 | Check mask 55 clear for I2C, FIFO and reset controls. |
| PWR_MGMT_1 | 6B | R/W, 40 | Check reset bit 7 clear. Write 01, wait 6 ms, verify with mask FF. |
| PWR_MGMT_2 | 6C | R/W, 00 | Write 00, mask BF. Enable all axes. |
| WHO_AM_I | 75 | RO, AF | No writes. |

The diagnostic does not issue a device reset. It refuses initialization if a reset is in progress or if guarded feature fields conflict with the profile. PWR_MGMT_1 clears sleep and selects CLKSEL=1, which lets the sensor use the PLL when ready and its oscillator before that. The 6 ms wait covers the specified 5 ms register-access delay after sleep. The driver writes and reads back PWR_MGMT_2, the five profile registers and INT_ENABLE, then waits 100 ms for settling. DS-000081 §3.1 reports 35 ms typical gyro startup. The 100 ms delay is an engineering margin and needs physical confirmation. Factory trim, offset registers, FIFO and hardware self-test are outside this procedure.

The sensor's data-ready source must be enabled for the documented status event. Its INT output can pulse. The STM32 never receives it as a configured interrupt. The application learns data readiness by reading 0x3A over I2C.

## Sampling and conversion

The filtered gyro path uses FCHOICE_B=0 and DLPF_CFG=6. The divider is effective in this mode and selects a nominal sensor register update rate of 1000/(1+9) = 100 Hz. Gyro bandwidth is 5 Hz and accelerometer bandwidth is 5.1 Hz. The narrow filters favor ordinary desk movement over short transients. The host reads and reports at about 10 Hz (100 ms between acquisition starts under normal timing), with no claim of complete capture of the 100 Hz stream or anti-aliasing at the host rate.

Each acquisition verifies the five contiguous settings, including both ranges, before converting. It clears the previous ready flag, polls up to eight times with 2 ms delays for a fresh conversion, burst-reads 14 bytes at 0x3B, then reads status again. Any failure during the transaction or a fresh event at the post-check invalidates that attempt. DS-000081 describes sequential I2C reads and RM-000030 defines the contiguous data map. An explicit guarantee that this part freezes all output words for the duration of a host burst was not found. The before-and-after guard rejects a burst that might cross an update and is conservative if an update occurs just after the burst. Host mocks exercise that decision. Behavior and timing on the fitted part remain to be verified.

Each word is assembled big-endian and interpreted as signed two's complement. The driver divides acceleration counts by 16,384 for g and gyro counts by 131 for degrees/s. The sensitive ±2 g and ±250 degrees/s ranges suit preliminary desk motion and can saturate on vigorous movement. Die temperature is nominally `25 + temp_raw / 326.8` in °C using the datasheet's nominal zero offset at 25 °C. It is a diagnostic die measurement. Ambient temperature still comes from the environmental sensor. Vector magnitudes are the square root of the sum of the three squared axes.

## Motion and errors

Motion asserts after two consecutive valid host samples where |acceleration magnitude − 1 g| ≥ 0.15 g or angular-rate magnitude ≥ 15 degrees/s. It clears after three consecutive valid samples with both values at or below 0.08 g and 8 degrees/s, respectively. Thresholds and counts are configurable in the helper and provisional pending physical tests. An invalid record resets motion history and prints `motion=NA`. Magnitude alone misses orientation changes with little angular rate at the host sample times. Integrated gyro drifts, and six axes alone cannot establish absolute heading, position or displacement.

One synchronous caller owns the bus. It uses one initialization attempt, one identity read and the existing bounded HAL operations (10 ms probe argument and 20 ms register argument plus HAL BUSY handling). The poll and read sequence permits at most two frame attempts for overrun and transient BUSY, NACK or timeout. Retry waits 2 ms. The adapter adds at most a 1 ms settling delay if hardware still reports a non-idle bus after a previous operation. There is no automatic bus or sensor reset during acquisition. Startup I2C2 recovery is described below. Range or profile drift invalidates conversion and latches the driver out until initialization. There is no new FreeRTOS task or concurrent bus access.

The UART distinguishes identity mismatch, initialization failure, configuration mismatch, not-ready and overrun, communication failure, timeout, invalid arguments and clipping. Failed bursts never publish partial words. At signed endpoints on any motion axis the diagnostic preserves raw counts and reports `CLIPPED` with converted fields unavailable. Zeros from a complete, verified frame are valid. Fatal setup errors use the existing LED indication. The UART uses the existing 384-byte buffer and 50 ms transmit timeout. At 115200 8N1 the line budget is 11,520 bytes/s. At ten lines per second even the 383-byte maximum payload uses 3,830 bytes/s.

[Software evidence](../verification/evidence/phase2-step2.5-icm20608-build.txt) · [Manual hardware test](../verification/PHASE2_STEP2.5_HARDWARE_TEST.md)

## Optional readable profile

`desksense_step2_icm20608_readable` shares the full-rate sensor setup, 100 ms polling loop and motion state. The report groups acquisitions by their start ticks into 1,000 ms intervals. Serial output follows the next acquisition at the interval boundary. The window anchor stays aligned if the loop runs late or the 32-bit HAL tick wraps. Any wholly missed windows are skipped.

The report includes the most recent sample's validity and values, peaks over valid samples, interval sample and register-read failure counts, and latched motion observations and new events. A recovered read retry increments the communication count even if the measurement is valid. The polling loop updates motion on every acquisition. Clearing the report never clears the motion state. The existing 384-byte UART buffer holds each summary row. [Serial output and manual commands](../verification/PHASE2_STEP2.5_HARDWARE_TEST.md#optional-one-second-view)

## Startup bus recovery in Step 2.5D

Both IMU diagnostic profiles attempt one bounded recovery if I2C2 is unavailable at startup. Success requires GPIO and controller idle checks before the existing 0x68 probe and 0xAF identity gate. A failed recovery reports the trigger, fault, clear-clock count, STOP status and last bus state, then stops before probing. Acquisition, motion logic and serial reporting rates remain as specified above. [Recovery algorithm](HARDWARE_I2C2_DESIGN.md#step-25d-startup-recovery)

The final hardware review confirmed normal isolated acquisition, stationarity and motion response for the fitted candidate. The observed WHO_AM_I matches the profile. The checks do not determine exact package marking or calibrated accuracy. Physical execution of the bus-clear path remains inconclusive. [Step 2.5C final report](../verification/PHASE2_STEP2.5_FINAL_REPORT.md)
