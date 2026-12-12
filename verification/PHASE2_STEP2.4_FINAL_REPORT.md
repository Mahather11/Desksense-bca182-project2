# Phase 2 Step 2.4C | AP3216C physical verification

**PASS for isolated ALS, proximity and IR acquisition, preliminary responsiveness, two-minute continuity, and manual reset recovery.** The operator confirmed repeated shading and unshading, repeated target approach and withdrawal, and use of the physical RESET button during the final capture. The saved logs independently establish the reported readings and startup sequence. The action times were not logged against sensor sequence numbers.

## Objectives and driver

The `desksense_step2_ap3216c` image uses STM32Cube HAL with one synchronous I2C2 caller. It checks logical idle, probes the candidate at seven-bit address `0x1E`, reads the settings, verifies continuous mode, and reads the low byte before the latched high byte for each channel. The HAL argument is `0x3C`. PF1/PF0 remain the shared hardware bus and PG13 remains deferred. The driver reports per-channel validity, overflow and hardware status. It polls without starting the FreeRTOS scheduler. The PE0/PE1 environmental diagnostic remains separate. [AP3216C design](../documentation/AP3216C_DESIGN.md)

## Evidence and ST-LINK upload

| Saved evidence under `verification/evidence/` | Bytes | SHA-256 |
|---|---:|---|
| [phase2-step2.4-ap3216c-build.txt](evidence/phase2-step2.4-ap3216c-build.txt) | 9,313 | `182edbddb3612708e07d7f48e40c09a771cbc04a2e931bc61aa0a56fc59c603f` |
| [phase2-step2.4-upload.txt](evidence/phase2-step2.4-upload.txt) | 2,498 | `e9130322d96b7e33c858dae632dd00a7ecb2ffe85c2d54a785480015974a89aa` |
| [phase2-step2.4-proximity-response.txt](evidence/phase2-step2.4-proximity-response.txt) | 14,297 | `89ae5a25978ff287428d81dadb07714ccde43dc59bf897961b106ef04df91faf` |
| [phase2-step2.4-hardware-serial.txt](evidence/phase2-step2.4-hardware-serial.txt) | 29,861 | `82bd23019d80c9c85caa0a90096659b5b31b63025b8a9e0f0cf16cccda5f8c46` |

The hashes cover the exact saved bytes, including line endings. The standalone `phase2-step2.4-light-response.txt` was not saved. ALS response is supported by the two available serial captures and the operator's separate confirmation of repeated shading. This review preserved the captures and their original anomalies. The public files scanned for credentials, personal filesystem paths and unique hardware identifiers had no apparent matches. The ignored local-only evidence was outside the scan.

The historical upload transcript identifies `desksense_step2_ap3216c`, `ststm32@20.0.0`, board `desksense_rtspark_hw11`, STM32Cube, and STM32F407ZGT6. It records the ST-LINK upload of `.pio/build/desksense_step2_ap3216c/firmware.elf`, with 924 B SRAM and 14,872 B flash. The transcript shows programming start and finish, verify start, `Verified OK`, target reset and `SUCCESS` in that order. The reported environment duration is 3.137 seconds. The historical Step 2.2 and Step 2.3 upload transcripts remain unavailable.

## Startup and recovery

The final capture contains this complete seven-line AP3216C startup block beginning at line 14:

~~~text
DeskSense PHASE2-STEP2.4 AP3216C diagnostic
ADDRESS=0x1E
I2C2_INIT=OK SCL=PF1 SDA=PF0 BUS_CLOCK_TARGET=100000
I2C2_IDLE=OK scl_high=1 sda_high=1 busy=0
PROBE=ACK attempts=1
SENSOR_INIT=OK mode=0x03 ALS_RANGE=0 ALS_CAL=0x40 PS_CFG=0x05 PS_MEAN=0x00 PS_WAIT=0x00
ALS_CONVERSION_PROFILE=REV086_PROVISIONAL first_wait_ms=200 poll_ms=1000
~~~

This shows bus initialization, high idle lines and clear BUSY, first-attempt ACK, and verified continuous ALS+PS+IR mode. The reported range is 0 and the calibration is unity. The PS configuration is `0x05` with default mean and wait settings. The first measurement was reported at 277 ms of device uptime. Rev 0.80 and Rev 0.86 publish different ALS constants, and the Rev 0.86 range-0 full scale and resolution disagree. The diagnostic deliberately uses the Rev 0.86 published per-count scale as provisional. Every usable record in both captures matches `als_raw × 0.35`. This confirms the arithmetic for the reported configuration. Reference-meter accuracy and fitted-part identity remain open. [Lite-On revision comparison](../documentation/AP3216C_DESIGN.md)

The operator previously observed the Phase 1 `DeskSense DIAG-1.7` image. The beginning of the final log contains Phase 1 diagnostic records, including a line merged with AP3216C sequence 24, then several AP3216C records before the complete banner. The correct AP3216C firmware was restored in the recorded successful upload and then ran. The operator confirms pressing RESET during the final capture. The complete banner and sequence restart at 1 support recovery and resumed acquisition after that reset. The historical firmware transition remains unexplained. No further startup banner or sequence restart appears in the accepted segment.

## Parsing and observed response

A Python parser required all 17 ordered fields from `seq` through `error` on each accepted record. In the proximity capture, line 6 contains the end of an incomplete record merged with a full sequence 954 record. Only the full suffix beginning at `seq=954` entered the analysis. The continuity analysis starts at line 21, following the exact startup block, and covers sequences 1–130. The earlier mixed or partial lines are outside that segment. The operator confirms repeated shading and unshading. The ALS changes are documented from records in the shared captures. The recurrence and magnitude of those changes do not establish exact action times, target distance, target material, or independent calibration.

| Proximity capture sequence | ALS raw min–max | Provisional lux min–max | PS raw min–max |
|---|---:|---:|---:|
| 954–963 | 14–18 | 4.90–6.30 | 0–11 |
| 964–974 | 0–5 | 0–1.75 | 10–392 |
| 975–984 | 14–17 | 4.90–5.95 | 0–7 |
| 985–996 | 0–12 | 0–4.20 | 12–598 |
| 997–1004 | 14–17 | 4.90–5.95 | 1–16 |
| 1005–1015 | 195–343 | 68.25–120.05 | 0–15 |
| 1016–1017 | 16–17 | 5.60–5.95 | 3–11 |

PS rose in two episodes and returned to 0–16 counts in sequences 997–1017. The peaks were 392 and 598 counts. The second peak occurred at sequence 993. The object flag asserted at sequences 990, 991 and 993–996. The ALS channel fell and recovered twice, later peaked at sequence 1015, and returned near baseline. The final continuity capture also contains light variation and a PS peak of 429 counts at sequence 40, with the object flag asserted at sequence 41. Those are physical sensor observations. Threshold flags are diagnostic and human occupancy was not validated.

## Statistics and continuity

| Metric | Proximity response | Post-reset continuity |
|---|---:|---:|
| Complete or recovered records | 64 | 130 |
| Sequences | 954–1017 | 1–130 |
| First / last uptime (ms) | 954,230 / 1,017,293 | 277 / 129,406 |
| First-to-last span (s) | 63.063 | **129.129** |
| Adjacent intervals, min / max / mean (ms) | 1,001 / 1,001 / 1,001 | 1,001 / 1,001 / 1,001 |
| Valid ALS / PS / IR records | 64 / 64 / 64 | 130 / 130 / 130 |
| Validity by channel | 100% each | 100% each |
| Missing / duplicate records | 0 / 0 | 0 / 0 |
| Measurement records with errors | 0 | 0 |
| Non-OK ALS / PS / IR statuses | 0 / 0 / 0 | 0 / 0 / 0 |
| ALS full-scale / IR overflow / PS overflow flags | 0 / 0 / 0 | 0 / 0 / 0 |
| Object flag assertions | 6 | 1 |

| Channel | Proximity min / max / mean / range | Continuity min / max / mean / range |
|---|---|---|
| ALS raw (counts) | 0 / 343 / 58.5625 / 343 | 0 / 20 / 14.7769 / 20 |
| Estimated lux (provisional) | 0 / 120.05 / 20.4969 / 120.05 | 0 / 7.00 / 5.1719 / 7.00 |
| PS raw (counts) | 0 / 598 / 93.8750 / 598 | 0 / 429 / 13.5308 / 429 |
| IR raw (counts) | 0 / 10 / 4.7188 / 10 | 0 / 10 / 4.7385 / 10 |

All 63 and 129 adjacent intervals, respectively, are 1,001 ms. The 129.129-second segment meets the preliminary 120-second criterion. It contains changing light and proximity readings. It does not establish constant-environment stability or the assignment's 30-minute integrated reliability.

## Reproduced software checks

Each command `python -m platformio run -e <environment>` succeeded in the current working tree.

| Environment | SRAM (B) | Flash (B) |
|---|---:|---:|
| `desksense_hw11` | 17,308 | 12,200 |
| `desksense_step2_probe` | 636 | 11,324 |
| `desksense_step2_env` | 764 | 12,824 |
| `desksense_step2_i2c2_probe` | 700 | 11,212 |
| `desksense_step2_ap3216c` | 924 | 14,872 |

The five documented strict GCC host suites were recompiled and run. Diagnostics passed 13 checks, software I2C 48, environmental sensor 71, hardware I2C2 68, and AP3216C 367. Total **567 passed**. Before-and-after hashes matched for 59 firmware, configuration, test, requirements, and evidence files. `git diff --check` passed.

## Closure and remaining work

The exact AP3216C part and revision, calibrated lux accuracy, controlled target distance/material, and PG13 interrupt behavior remain unverified. PS raw counts have no centimeter mapping in this test. Overflow and communication failure handling passed mock checks. The physical captures did not exercise these failure modes. Actual I2C timing and pull-up resistance, concurrent FreeRTOS acquisition and long-term reliability remain open. The Step 2.2 AHT10/AHT21 identity discrepancy remains unresolved.

The upload and serial evidence satisfy isolated physical acquisition, preliminary response, reset recovery, and continuity. The missing standalone light capture limits independent measurement of the stimulus timing and is recorded as a gap in the evidence package. Phase 2 remains open. The proposed ICM20608-G identification and polling milestone is ready for separate authorization. [Step 2.5 handoff](../documentation/PROJECT_HANDOFF.md#proposed-step-25-icm20608-g-accelerometer-and-gyroscope)
