# Environmental sensor identity and software I2C foundation

**Milestone:** Phase 2, Step 2.2
**Status** — Step 2.2C verified the candidate measurement path on the fitted board after a calibrated-ready status. The physical model, reference accuracy, bus waveform and actual bus frequency remain unverified. Initialization of an unready device is unsupported.

## Identity discrepancy

The assignment requires an AHT10. The architect-reviewed HW1.1 schematic identifies U8 as AHT21. The documented bus is software I2C at SCL PE0 and SDA PE1, with a seven-bit address of 0x38 and external pull-ups. Both candidate devices use that address; the user-provided ACK at 0x38 confirms only a responding address, not which device is fitted.

The manufacturer documents identify package sizes (AHT10 4 x 5 mm; AHT21 3 x 3 mm), but package appearance alone is not sufficient proof when board construction or marking is obscured. Require a clear U8 marking, revision-specific bill of materials, or other authoritative part record before selecting a final driver.

## Manufacturer protocol comparison

| Item | AHT10 | AHT21 |
|---|---|---|
| Document | Aosong AHT10 Technical Manual V1.1 | Aosong AHT21 Data Sheet V1.0, May 2021 |
| Supply range | 1.8 to 3.6 V | 2.2 to 5.5 V |
| Seven-bit address | 0x38 | 0x38 |
| Power-on readiness | Manual says up to 20 ms to idle; its read procedure conservatively says wait 40 ms before status check | At least 100 ms, with SCL high |
| Calibration status | Read status; manual procedure says inspect bit 3 and initialize with E1 08 00 if not calibrated. The same manual's status table labels calibration as bit 4. This internal inconsistency must be resolved against a confirmed part/revision before driver implementation. | Read status with 0x71; if (status & 0x18) is not 0x18, initialize registers 0x1B, 0x1C, and 0x1E. The data sheet refers to an official example for register initialization details; this project does not invent those values. |
| Measurement | AC 33 00 | AC 33 00 |
| Measurement wait/status | Wait at least 75 ms; status bit 7 indicates busy | Wait at least 80 ms; status bit 7 indicates busy |
| Returned measurement | Six bytes | Six measurement bytes; an optional seventh CRC byte is documented |
| CRC | No CRC byte is specified in the cited AHT10 read sequence | Optional CRC-8, initial value FF, polynomial x8 + x5 + x4 + 1 (0x31) |
| Conversion | RH = SRH / 2^20 x 100%; T(C) = ST / 2^20 x 200 - 50 | Same stated humidity and temperature formulas |
| Reset | Soft reset BA; manual says reset takes no more than 20 ms | A reset operation is not established from the cited data-sheet procedure; do not assume AHT10 reset compatibility |

AHT10 manual V1.1 also documents standard I2C timing up to 100 kHz (and a separate fast-mode range). The AHT21 data sheet's recommended range is 10 to 400 kHz. A nominal 100 kHz software bus is conservative for both candidates.

The manufacturer documents reviewed here do not specify a unique model-identification command or register. Reliable software-only identification is therefore not established. Shared address, ACK, common measurement command, and overlapping data layout are insufficient identification evidence.

## Software I2C design

The original HAL-independent protocol core is in include/soft_i2c.h and src/soft_i2c.c. Its GPIO and cycle-timer port is provided by include/soft_i2c_stm32.h and src/soft_i2c_stm32.c. The host suite uses mocked line/timer behavior and is not physical bus verification.

- SCL is PE0; SDA is PE1, from the project's HW1.1 mapping.
- The STM32 adapter preloads both output latches released/high before selecting GPIO open-drain output mode; it then releases both pins. GPIOE uses no internal pull because external pull-ups are shown. A released open-drain pin is never actively driven high.
- The bus timing starts with 5 us low/high phase delays, nominally 100 kHz before GPIO overhead or RTOS preemption. Actual frequency and waveform are not measured.
- DWT CYCCNT is enabled after system clock configuration. HCLK is read at runtime and must be an integral number of MHz; the counter is checked for progress. Timeout arithmetic uses unsigned cycle deltas and accepted intervals below 2^31 cycles, including wraparound.
- The configured clock-stretch limit is 1 ms; an in-flight bus transaction has a 5 ms overall limit. Failure to advance the timing source returns TIMER_UNAVAILABLE. No transaction disables interrupts.
- Idle checking distinguishes a busy/stuck bus. Explicit recovery releases both lines, waits boundedly for SCL, then issues at most nine SCL pulses when SDA is held low. A STOP is generated if SDA releases; otherwise recovery returns BUS_STUCK with both pins released.
- Results distinguish invalid arguments/state, bus busy, address NACK, data NACK, transaction timeout, clock-stretch timeout, bus stuck, and timer unavailable.
- The synchronous core owns no mutex and is not safe for concurrent or ISR callers. The probe and environmental diagnostic each own the bus in their separate images. Future acquisition must use one bus-owner task or a caller-owned mutex held across the complete transaction; do not lock through the 75-80 ms sensor conversion wait. This PE0/PE1 bus is separate from future shared hardware I2C2.
- The address probe performs no sensor conversion. The environmental diagnostic converts the six-byte frame without requesting optional CRC.

## Isolated address probe

The new PlatformIO environment is desksense_step2_probe. It selects a separate probe main behind DESKSENSE_STEP2_PROBE_BUILD and leaves desksense_hw11's diagnostic main and configuration unchanged. The probe initializes PE0/PE1, checks idle, performs at most one bounded bus recovery if needed, and sends only START + 0x38 write-address + STOP. It never scans other addresses or sends sensor-specific commands.

The result explicitly says model=UNIDENTIFIED for both ACK and NACK. The saved user-provided serial capture reports `I2C_INIT=OK`, `I2C_IDLE=OK`, and `PROBE address=0x38 ACK model=UNIDENTIFIED`. No sensor-specific command or measurement was performed. The recovered original upload transcript records ST-LINK programming, `Verified OK`, target reset, and success. It was not generated during this review; see `verification/evidence/phase2-step2.1-upload.txt`.

## Authoritative sources

- Aosong, AHT10 Technical Manual V1.1: https://www.aosong.com/userfiles/files/media/aht10%E8%A7%84%E6%A0%BC%E4%B9%A6v1_1%EF%BC%8820191015%EF%BC%89.pdf
- Aosong, AHT21 Data Sheet V1.0, May 2021: https://www.aosong.com/userfiles/files/media/Data%20Sheet%20AHT21.pdf
- ST, RM0090 Reference Manual for STM32F405/407: https://www.st.com/resource/en/reference_manual/rm0090-stm32f407-advanced-armbased-32bit-mcus-stmicroelectronics.pdf
- ARM, DWT cycle counter knowledge article: https://support.arm.com/documentation/ka001406/1-0

The source register records these references. Manufacturer documents are consulted as technical references only; the PDFs are not copied into this repository.

## Phase 2 Step 2.2 candidate driver

The isolated desksense_step2_env target uses the existing PE0/PE1 software-I2C core through an original sensor adapter. It prints PROTOCOL=AHT21_CANDIDATE MODEL=UNCONFIRMED; it does not identify U8 from address or status. This is a guarded diagnostic path, not a final model-qualified production driver.

Protocol policy:

- Wait at least 100 ms after startup, read the status byte at seven-bit address 0x38, and accept only an idle status with (status & 0x18) == 0x18, following the AHT21 V1.0 data sheet.
- Send no reset or calibration/register initialization writes. If the readiness check fails, return INITIALIZATION_REQUIRED_UNSUPPORTED, print invalid values as NA, and retry the status check on the next two-second cycle.
- For a ready candidate only, wait 10 ms, write the shared measurement trigger AC 33 00, wait 80 ms, and read at most five status/data frames with 10 ms between busy polls. Each I2C transaction is individually stopped before conversion waits.
- Read a six-byte total frame: status plus five measurement bytes. The AHT21 data sheet describes CRC as optional; the cited AHT10 measurement sequence does not include a CRC byte. This implementation does not request or validate CRC.
- Decode 20-bit raw humidity and temperature with the manufacturer formulas and accept only their documented common range of -40..85 C and 0..100 %RH. Invalid status, busy timeout, communication errors, wrong frame length, and out-of-range data never become zero-valued measurements.

This gate intentionally may reject a valid but uncalibrated/otherwise unready sensor. The AHT10 V1.1 manual is internally inconsistent about its calibration bit (procedure says bit 3; status table labels bit 4) and gives an AHT10-specific initialization command. The AHT21 data sheet refers to vendor sample code for initialization register values without supplying those values in its procedure. Consequently, do not add initialization until U8 is identified and exact values are verified from an authoritative source for that part/revision.

The diagnostic runs synchronously in main() and does not start the FreeRTOS scheduler or allocate tasks. It reuses the existing clock, HAL timebase, UART, LEDs, and software-I2C pin mapping; nominal reports are spaced two seconds apart. It is a separate PlatformIO environment, leaving desksense_hw11 and desksense_step2_probe configurations intact. The operator’s captures show the ready-state path succeeded after reset in both runs. Temperature and RH rose and fell in the response trial. Reference accuracy and controlled response time await separate measurement. [Step 2.2C hardware evidence](../verification/PHASE2_STEP2.2_FINAL_REPORT.md)