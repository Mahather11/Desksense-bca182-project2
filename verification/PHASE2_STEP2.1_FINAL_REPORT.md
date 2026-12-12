# Phase 2 Step 2.1C - Physical Software I2C Verification and Milestone Review

**Review date:** 2026-12-12 (Asia/Manila)  
**Overall status:** PASS for the defined Step 2.1 software and address-probe scope. The recovered original upload transcript verifies ST-LINK programming/target verification; the serial capture records initialization, idle, and one 0x38 ACK. U8 identity/readings and electrical characterization remain unverified.  
**Scope:** Evidence review and documentation plus software-only validation. No board/USB/COM/debugger access, upload, reset, erase, flash, or physical measurement occurred during this review. No firmware, configuration, or test source was changed in this documentation task.

## 1. Milestone objective

Record physical board and one-shot address-probe evidence for the existing Step 2.1 software I2C foundation without implementing environmental sensing or assuming U8 identity.

## 2. Physical board identification

The project architect reports visually inspecting user-provided front/back photographs and confirming an RT-Spark Spark-1 board, PCB marking `HW: V1.1`, literal additional marking `24/23`, `www.rt-thread.org`, and an installed RW007 module. No date meaning is assigned to `24/23`. The images are not in the repository and this agent did not personally inspect them. The MCU package marking and U8 top marking remain unreadable.

## 3. Software I2C design and evidence

`src/soft_i2c.c` is a HAL-independent synchronous core. `src/soft_i2c_stm32.c` maps it to schematic-documented PE0=SCL and PE1=SDA, open-drain with no internal pulls. The adapter releases both lines before enabling output mode and uses DWT cycle timing. Configured timing is a 5 us half-period (nominally about 100 kHz before GPIO overhead/preemption), 1 ms stretch limit, 5 ms transaction limit, and up to nine recovery pulses. These values are software settings, not physical measurements. Calls are not internally serialized or ISR-safe; a future caller must use one bus owner or external transaction-level serialization.

The isolated `desksense_step2_probe` image performs one write-address transaction for 7-bit address 0x38. It does not scan addresses, issue sensor-specific commands, or start the FreeRTOS scheduler.

## 4. Reproduced software validation

Host suites:

```powershell
$softExe = Join-Path $env:TEMP 'desksense_step2_soft_i2c_test.exe'
gcc -std=c11 -Wall -Wextra -Werror -pedantic -I include src/soft_i2c.c tests/soft_i2c_test.c -o $softExe
& $softExe
$diagExe = Join-Path $env:TEMP 'desksense_diagnostic_status_test.exe'
gcc -std=c11 -Wall -Wextra -Werror -pedantic -I include src/diagnostic_status.c tests/diagnostic_status_test.c -o $diagExe
& $diagExe
```

`soft_i2c: 48 checks passed`; `diagnostic_status: 13 checks passed`.

```powershell
python -m platformio run -e desksense_hw11
python -m platformio run -e desksense_step2_probe
```
| Build | Result |
|---|---|
| `desksense_hw11` | SUCCESS; STM32F407ZGT6; RAM 17,308 / 131,072 bytes; Flash 12,200 / 1,048,576 bytes |
| `desksense_step2_probe` | SUCCESS; STM32F407ZGT6; RAM 636 / 131,072 bytes; Flash 11,324 / 1,048,576 bytes |

The default diagnostic memory report matches the pre-Step-2.1 baseline. The I2C implementation adds no FreeRTOS task, queue, or recurring allocation.

## 5. ST-LINK upload report

The recovered transcript is stated by the user to come from the original successful terminal output, with personal directory prompts and trailing whitespace removed; it is not a new upload. It records command `python -m platformio run -e desksense_step2_probe -t upload`, environment `ststm32@20.0.0`, framework `stm32cube`, target STM32F407ZGT6, `upload_protocol = stlink`, OpenOCD 0.12.0 development build, 636 bytes RAM, 11,324 bytes Flash, `Programming Started`, `Programming Finished`, `Verify Started`, `Verified OK`, `Resetting Target`, and SUCCESS. Build and upload durations are 1.913 s and 3.524 s.

The recovered file `verification/evidence/phase2-step2.1-upload.txt` is 3,988 bytes; SHA-256 `9A42420BBA978C479B3B655B8311AFD58F8A14D06F455EAD46DB426D0EC3F26D`. The inspected contents agree with the supplied upload summary and probe capture. The transcript was not generated or edited during this review.

## 6. Serial address-probe capture

`verification/evidence/phase2-step2.1-hardware-probe.txt` is 481 bytes; SHA-256: `BD4DCBA265439259948387AAD9AC7F8AFE4972186D4FB457200799F07AD2ECFC`. It was preserved. The capture contains a partial monitor header followed by:

```text
DeskSense PHASE2-STEP2.1 address probe
CLK=PLL SYSCLK=168000000 HCLK=168000000Hz
I2C_INIT=OK
I2C_IDLE=OK
PROBE address=0x38 ACK model=UNIDENTIFIED
```

This is user-provided hardware serial evidence that the probe ran, reported its configured clock fields, initialized, found the bus idle, and saw one ACK at 0x38 through the configured PE0/PE1 implementation. It does not independently measure clock accuracy or pin continuity.

## 7. Acceptance summary

- Software I2C mocks 48/48; diagnostic host tests 13/13: PASS.
- Both requested PlatformIO builds: PASS, with memory above.
- PCB HW: V1.1 and board family: user/architect-reported from photographs; MCU marking remains unreadable.
- Probe initialization, idle check, and one address ACK: PASS for the limited observed probe scope.
- ST-LINK upload/verify: recovered original transcript confirms programming, target verification, and successful completion; no new upload occurred during this review.
- Exact U8 model, valid readings, and electrical/timing behavior: NOT TESTED.
- Step 2.1C acceptance for the defined software/address-probe scope: PASS; both original upload and serial probe captures are present and consistent. Sensor identity/readings and electrical/timing characterization remain NOT TESTED and are outside this closure scope.
## 8. Limitations and sensor discrepancy

The probe does not establish whether U8 is AHT10, AHT21, or another part; valid temperature/humidity readings; calibration status; CRC behavior; physical SCL frequency/waveform; pull-up values; clock stretching or recovery on hardware; long-term reliability; or concurrent FreeRTOS acquisition. The probe does not start FreeRTOS. The assignment specifies AHT10 while the HW1.1 schematic labels U8 AHT21. Both candidates use 0x38, so ACK cannot resolve the discrepancy. The reviewed AHT10 manual also conflicts on a calibration-status bit; the AHT21 datasheet defers some initialization detail. No model-specific behavior is inferred from the ACK.

Scans of both recovered evidence files found no credentials, personal filesystem paths, or unique hardware serial/MCU identifiers. COM5 appears as a port name only; the upload transcript contains no personal directory prompt.

## 9. Step 2.2 recommendation

Step 2.2 planning may proceed, but driver implementation should wait for a readable U8 marking or an authoritative revision-specific BOM/model record. If neither is available, obtain manufacturer/board-architect confirmation; do not infer model from the address. Then select one documented protocol and validate initialization/status, conversion timing, data integrity (including CRC only if applicable), units/ranges, and repeated real readings. Do not issue model-specific initialization/reset commands while the part is unidentified. A shared measurement command or data layout does not establish compatibility. Use the [AHT10 Technical Manual V1.1](https://www.aosong.com/userfiles/files/media/aht10%E8%A7%84%E6%A0%BC%E4%B9%A6v1_1%EF%BC%8820191015%EF%BC%89.pdf) and [AHT21 Data Sheet V1.0](https://www.aosong.com/userfiles/files/media/Data%20Sheet%20AHT21.pdf) as protocol authorities. Resolve the AHT10 calibration-bit inconsistency and obtain AHT21 register-initialization details from an official source before coding. Step 2.2 has not started or been authorized here.

## 10. Repository state

Branch `main`; HEAD `478e47ce0e173ab9c6fa9933c39da75d4e7d6df4`. Existing Step 2.1 code changes and untracked `.vscode/` and `h origin main` were present before this documentation task and were preserved. This task modifies documentation only. Nothing was staged, committed, or pushed.