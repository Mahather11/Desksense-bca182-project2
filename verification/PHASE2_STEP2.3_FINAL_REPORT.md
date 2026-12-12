# Phase 2 Step 2.3C | Physical I2C2 address verification

**PASS for the isolated hardware I2C2 and physical address-probe scope.** After the operator-reported manual reset, the intended diagnostic initialized I2C2, passed its logical idle checks and received an ACK from each of the three expected addresses on the first attempt. Step 2.4 is proposed for separate authorization.

## Objective and configuration

Step 2.3 verifies the shared I2C2 bus can reach the three schematic-listed addresses. The isolated `desksense_step2_i2c2_probe` image uses STM32Cube HAL with one synchronous bus owner and uses USART1 for the diagnostic output. The PE0/PE1 software I2C path at 0x38 remains separate.

The capture reports `I2C2_INIT=OK SCL=PF1 SDA=PF0 AF=4 MODE=OPEN_DRAIN`, `BUS_CLOCK_TARGET=100000 PCLK1=42000000` and `I2C2_IDLE=OK scl_high=1 sda_high=1 busy=0`. These are the configured MCU settings and software-observed line state. The idle result covers high inputs, a ready HAL state, a clear controller BUSY flag and no pending START/STOP. The 42 MHz APB1 clock and 100 kHz bus target are reported settings. [I2C2 design](../documentation/HARDWARE_I2C2_DESIGN.md)

## Evidence and findings

| Saved evidence | Bytes | SHA-256 |
|---|---:|---|
| [phase2-step2.3-hardware-probe.txt](evidence/phase2-step2.3-hardware-probe.txt) | 1,080 | `9e088455fe5d1d8f110a30e1597935a450249fd49f5e6841671fb8174f7d6861` |
| [phase2-step2.3-hardware-i2c2-build.txt](evidence/phase2-step2.3-hardware-i2c2-build.txt) | 7,098 | `196ee7e6dd07cbd5321566e15edecc58ee20fedf5a2c7609685ba93b3323ad97` |

The hashes cover the exact saved bytes, including line endings. The probe capture came from the operator's terminal with the personal directory prompt removed before this review. The saved command is `python -m platformio device monitor -e desksense_step2_i2c2_probe -p COM5 -b 115200`. The original Step 2.3 ST-LINK upload transcript is unavailable. The banner establishes execution of the intended image. Independent evidence of programming verification is unavailable.

The first observed startup starts partway through the banner and contains two complete ACK lines before the merged line at line 12. That line contains a stray initial `P` followed by the full diagnostic banner text. The acceptance review located the full banner text within that line and parsed the following complete setup, probe and summary records. The original text and anomalies are preserved. Their cause is undetermined, and the incomplete segment supplies no conclusive result for the unobserved address.

The operator reported pressing RESET during capture. After the full banner text, the diagnostics show fresh initialization, idle success and the full address list and summary. This verifies operation following the reported manual reset. The capture contains no reset-cause register or repeated recovery trials.

| Schematic candidate | Seven-bit address | HAL argument | Calls | Result |
|---|---:|---:|---:|---|
| AP3216C | `0x1E` | `0x3C` | 1 | ACK |
| ICM20608-G | `0x68` | `0xD0` | 1 | ACK |
| ES8388 | `0x10` | `0x20` | 1 | ACK |

The HAL argument is the seven-bit address shifted left once in the firmware. The serial output identifies the seven-bit address. The three records reconcile with `SUMMARY attempted=3 ack=3 failed=0 skipped=0`. The address-level result is **3/3 (100%)** in the complete segment.

## Reproduced software validation

| PlatformIO command | Result | SRAM (B) | Flash (B) |
|---|---|---:|---:|
| `python -m platformio run -e desksense_hw11` | PASS | 17,308 | 12,200 |
| `python -m platformio run -e desksense_step2_probe` | PASS | 636 | 11,324 |
| `python -m platformio run -e desksense_step2_env` | PASS | 764 | 12,824 |
| `python -m platformio run -e desksense_step2_i2c2_probe` | PASS | 700 | 11,212 |

Recompiled and ran the documented strict GCC suites. Diagnostics passed 13 checks, software I2C 48, environmental sensor 71 and hardware I2C2 68. Total **200 passed**. These counts and build sizes reproduce the software evidence above. Before-and-after SHA-256 comparisons cover the firmware, build configuration, test sources and previous evidence files, including uncommitted Step 2.3 files. `git diff --check` passed.

The privacy scan covered 35 intended public README, documentation and verification files. It found no apparent credentials, personal filesystem paths or unique hardware identifiers. The retained local-only evidence was outside this scan.

## Limits and closure

- The ACKs establish address-level communication on this board under the tested condition. The actual bus frequency, waveforms and pull-up resistance remain unmeasured.
- Exact peripheral identity, register correctness, light and proximity measurement, accelerometer and gyroscope measurement, ES8388 audio, and interrupt behavior on PG12/PG13 remain unverified.
- Concurrent FreeRTOS bus ownership, repeatability across board runs, long-term shared-bus reliability and the assignment's 30-minute integrated test remain open.
- The earlier PE0/PE1 environmental measurement milestone retains its ready-state scope. The assignment names AHT10 and the schematic labels U8 AHT21. Physical U8 identity remains unresolved.

The complete capture and software regressions meet the Step 2.3 acceptance criteria. Phase 2 remains open. The proposed Step 2.4 milestone is a polling diagnostic for ambient light and proximity at 0x1E with register behavior checked against the manufacturer datasheet. [Step 2.4 proposal](../documentation/PROJECT_HANDOFF.md#proposed-step-24-ap3216c-ambient-light-and-proximity)
