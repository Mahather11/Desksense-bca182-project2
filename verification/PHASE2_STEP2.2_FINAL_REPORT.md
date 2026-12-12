# Phase 2 Step 2.2C | Environmental sensor hardware verification

**PASS for isolated temperature and humidity acquisition.** Both user captures show the environmental diagnostic starting, accepting the candidate readiness status and acquiring measurements. The continuous capture exceeds the two-minute requirement. Phase 2 remains open. The next proposed milestone is the separate hardware I2C2 foundation.

## Evidence and provenance

The operator supplied terminal captures and reported a manual reset and an environmental change. The review used the saved files and host tools. Sizes and SHA-256 below cover each public file as stored, including terminal text and line endings.

| File under `verification/evidence/` | Bytes | SHA-256 |
|---|---:|---|
| [phase2-step2.2-environment-response.txt](evidence/phase2-step2.2-environment-response.txt) | 4,523 | `1afe009b35a7d836dbca6e99ca5fb0e7451d37ab3c333a1ea06d1a75c7df8287` |
| [phase2-step2.2-hardware-serial.txt](evidence/phase2-step2.2-hardware-serial.txt) | 4,918 | `bc58ecc537fc486288bd5986d996d3b16329586f9700672b6c0c6481e414982f` |
| [phase2-step2.2-environmental-driver-build.txt](evidence/phase2-step2.2-environmental-driver-build.txt) | 3,606 | `e07b57d706b181b8c53d3bded35a0fddce87929d397ab652874dca24e2791f25` |

The original `phase2-step2.2-upload.txt` is unavailable. The banner establishes execution of the intended diagnostic. Independent confirmation of the Step 2.2 ST-LINK programming and verify operation is unavailable. The earlier Step 2.1 upload transcript pertains to a different image.

The original continuity capture is retained locally at `verification/local-only-evidence/phase2-step2.2-hardware-serial.txt` (4,976 bytes, SHA-256 `e1fa7c539a979ecfb1b0e2b43660ee737f3319c8cb1ac2585332d5e709253f66`). `git check-ignore -v` confirmed the repository ignores the archive. The public copy in the table omits only the 58 directory-path bytes from the PowerShell prompt on line 1. The monitor command and every byte from line 2 to EOF, including the startup banner, line endings and all 62 post-banner measurements, match the original. Independent parsing of both files reproduced the continuity statistics below. A privacy scan of the 24 intended public Step 2.2 files found no apparent credentials, personal paths or unique hardware identifiers.

## Driver and observed startup

The standalone `desksense_step2_env` main binds the AHT driver to the existing open-drain PE0/PE1 software I2C adapter. It checks idle and the status at seven-bit address 0x38, waits for conversion after the shared trigger, bounds busy polling, then decodes a six-byte frame into temperature and humidity. Serial output reports validity per acquisition. HAL supplies the millisecond timebase. The diagnostic runs synchronously without starting the FreeRTOS scheduler.

Each capture contains exactly one instance of this five-line startup sequence:

~~~text
DeskSense PHASE2-STEP2.2 environmental diagnostic
ADDRESS=0x38 PROTOCOL=AHT21_CANDIDATE MODEL=UNCONFIRMED
I2C_INIT=OK SCL=PE0 SDA=PE1
I2C_IDLE=OK
INIT=OK status=CALIBRATED_READY no_init_write
~~~

The firmware reported a successful bus setup, idle bus, clear busy bit and ready mask `(status & 0x18) == 0x18`. It proceeded directly to acquisition with no calibration initialization write. Schematic U8 is labeled AHT21 and the assignment names AHT10. The captured status and decoded measurements support this ready-state protocol on the fitted board. Exact part identity still requires a readable marking or an authoritative board part record. Initialization of an unready device remains unsupported.

## Capture analysis

A Python parser located each exact startup block and matched complete measurement lines after it, in file order. It checked the sequence and device uptime of every adjacent pair, counted valid flags and error codes, and calculated arithmetic means and extrema from the printed decimal values. Both post-banner segments contain only complete records. The two captures are separate runs.

| Metric | Environmental response | Two-minute continuity |
|---|---:|---:|
| Post-banner sequence | 1–53 | 1–62 |
| First / last uptime (ms) | 211 / 104,107 | 211 / 122,107 |
| First-to-last interval (ms) | 103,896 | **121,896** |
| Valid / total | 53/53 (100%) | 62/62 (100%) |
| Reported errors / missing sequences | 0 / 0 | 0 / 0 |
| First adjacent interval (ms) | 1,896 | 1,896 |
| Subsequent adjacent intervals | 51 × 2,000 ms | 60 × 2,000 ms |
| Temperature min / max / mean (°C) | 31.26 / 32.29 / 31.5394 | 31.25 / 32.10 / 31.5002 |
| Temperature range (°C) | 1.03 | 0.85 |
| RH min / max / mean (%) | 82.25 / 87.30 / 83.1258 | 83.14 / 90.40 / 84.3435 |
| RH range (percentage points) | 5.05 | 7.26 |
| Temperature and RH maxima at same sequence / uptime (ms) | 18 / 34,107 | 20 / 38,107 |

In the response run, temperature and RH rose from 31.42 °C and 82.81% to their joint peak, then fell to 31.26 °C and 82.82% by sequence 53. This supports preliminary responsiveness. The stimulus timing and magnitude were uncontrolled, and no independent reference thermometer or hygrometer was used.

Before the response banner the file contains a leading partial line, complete records 5 and 6, and a merged line containing fragments from sequences 7 and 11. These are preserved terminal capture anomalies of undetermined origin. All pre-banner text was excluded from the statistics.

The continuous file has one complete pre-banner record, sequence 267 at 532,274 ms. After the operator-reported manual reset, uptime restarts, sequence 1 appears at 211 ms, and sensing resumes automatically. Both captures show this restart sequence. There is no subsequent banner, counter reversal, duplicate or gap in either post-banner segment. The logs support recovery after reset. They contain no hardware reset-cause register.

The first report includes the one-time sensor startup wait. The firmware schedules subsequent cycles against a two-second deadline and timestamps each completed acquisition. This accounts for the shorter first interval. The 120-second criterion passes even when measured from the first reading, independently of the time spent starting up. Device uptime supplies timing here. Clock accuracy, bus waveforms, actual I2C frequency and pull-up resistances were not measured. FreeRTOS acquisition, long-term reliability and the 30-minute integrated test remain pending.

## Serial fields and later telemetry

| Field | Meaning and proposed use |
|---|---|
| `seq` | Measurement attempt counter per boot. A future MQTT consumer can detect gaps and duplicates within a boot session. |
| `uptime_ms` | Milliseconds since device startup. Use for ordering, intervals and restart detection. Provide a synchronized device timestamp or an explicitly labeled ingestion timestamp for InfluxDB wall-clock time. |
| `valid` | Whether this acquisition produced usable numeric values. Retain it for quality monitoring. |
| `temp_c` | Temperature in degrees Celsius. Store as a numeric field for valid samples. |
| `rh_pct` | Relative humidity in percent. Store as a numeric field for valid samples. |
| `error` | Per-attempt status. Preserve failures alongside sequence and validity. Exclude invalid or NA values from numeric aggregates. |

## Software regression

All three requested PlatformIO builds exited successfully in the reviewed working tree with ststm32 20.0.0 and STM32CubeF4 1.28.3. Results agree with the earlier clean-build artifact. The current commands were ordinary builds.

| Command | RAM used (B) | Flash used (B) |
|---|---:|---:|
| `python -m platformio run -e desksense_hw11` | 17,308 | 12,200 |
| `python -m platformio run -e desksense_step2_probe` | 636 | 11,324 |
| `python -m platformio run -e desksense_step2_env` | 764 | 12,824 |

The denominator for each image is 131,072 B RAM and 1,048,576 B flash. Each host suite was recompiled with GCC using `-std=c11 -Wall -Wextra -Werror -pedantic -I include` and executed. The source lists and PowerShell reproduction commands are in the linked build evidence. The AHT suite passed 71 checks, software I2C passed 48 and diagnostics passed 13, totaling **132 passed, zero failures**. The review compared working-tree file hashes before and after, including pre-existing uncommitted sources.

## Closure and Step 2.3 handoff

Step 2.2 is closed for ready-state physical acquisition, preliminary environmental response, manual reset recovery and two-minute continuity. Exact U8 identity, calibrated accuracy and the longer integrated test retain separate verification entries. The earlier procedure suggested ten minutes of observation. These captures establish the authorized two-minute milestone.

Step 2.3 is ready for separate authorization. The [project handoff](../documentation/PROJECT_HANDOFF.md) describes the proposed STM32Cube HAL I2C2 probe, error handling, host tests and shared-bus ownership. Its PF1/PF0 bus and peripheral addresses are schematic-derived and still await physical verification.
