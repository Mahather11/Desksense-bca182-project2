# Step 2.6E.3A integrated hardware verification

**PASS for the approximately two-minute integrated hardware checkpoint.** The project owner's ST-LINK transcript and post-reset serial capture support startup and concurrent environmental and optical acquisition, repeatable optical response, steady reporting, and measured resource headroom for this workload. The first-to-last observation span is 118 seconds. The image has one production hardware I2C2 task, so the capture establishes uncontended operation. [Upload transcript](evidence/phase2-step2.6e3a-integrated-upload.txt) · [Serial capture](evidence/phase2-step2.6e3a-integrated-serial.log)

## Evidence preservation

The reviewed main commit was `8f7cbf43a13a67c3a228958b22f24b04f741e425`, matching the local `origin/main` reference. The project owner's original logs remain in `logs/`. The evidence copies were compared byte for byte to the originals. A decoded review and scan found no credentials, personal absolute filesystem paths, or unique hardware IDs in either capture.

| Evidence | Raw size | Original SHA-256 | Preserved SHA-256 |
|---|---:|---|---|
| `logs/step2.6e3-integrated-upload.txt` → `phase2-step2.6e3a-integrated-upload.txt` | 5,278 B | `238d282e902e8103a147c60f7c3ef1c4e79a118068e53f950ab51beb1b17d139` | `238d282e902e8103a147c60f7c3ef1c4e79a118068e53f950ab51beb1b17d139` |
| `logs/device-monitor-261212-224528.log` → `phase2-step2.6e3a-integrated-serial.log` | 61,893 B | `0e13cfc6ab1186520eceeb5269eabdb60477f1e0620a83958470a7f6f3957f36` | `0e13cfc6ab1186520eceeb5269eabdb60477f1e0620a83958470a7f6f3957f36` |

The upload transcript retains its UTF-16LE BOM and CRLF. The serial capture retains its UTF-8 bytes and 615 CRCRLF record delimiters, plus an unterminated tail. No normalization was applied to either archived file. For analysis, Python decoded the upload according to its BOM and split the serial text on each CRCRLF as a single record delimiter. Joining those serial records with LF produces a 60,663-byte analytical representation with SHA-256 `af11f48801465f22d4d942885fcc0cc3f954fb6be66733bbdfcc4dd1a1d1169a`. That representation was used to check line-ending effects and was not saved as evidence. The Git attributes for the two evidence paths disable line-ending conversion. The raw serial path also has a narrow Git whitespace exception for the extra carriage return at each line ending.

## Programming and startup

The transcript identifies `desksense_step2_integrated` and the ST-LINK upload protocol. It records programming completion, `Verified OK`, target reset, and overall `SUCCESS` in 3.492 seconds. The PlatformIO size report gives 33,532 B SRAM (25.6%) and 26,004 B flash (2.5%). The PowerShell `NativeCommandError` wrapper around the OpenOCD banner remains in the evidence. Programming status comes from the subsequent OpenOCD and PlatformIO success markers.

The restart banner identifies STM32F407ZGT6, HAL `0x01080500`, FreeRTOS V10.3.1, a 32,768 B heap, the environmental candidate at `0x38` and AP3216C at `0x1E`. The next record has `init=OK final=OK scl=1 sda=1 busy=0 recovery=0 pulses=0 stop=0`. I2C2 was reported idle and startup needed no recovery.

The capture begins during an earlier run. Its five health records span ticks 463,000–467,000, with four complete environmental reports and four complete optical reports. A partial environmental sequence 234 ends at `error=N` immediately before the restart banner on the same record. The banner and next health tick of 1,000 establish the run boundary. This restart is consistent with the instructed manual reset. No additional reset or missing health record appears in the post-restart segment.

## Continuity and sensor response

| Post-reset check | Reproduced result |
|---|---|
| Health reporting | 119 consecutive records, ticks 1,000–119,000, 118 one-second intervals. RTOS and HAL deltas were 1,000 ticks throughout. HAL ticks ran from 1,040 to 119,040. |
| Environmental reporting | 119 complete, current, valid reports covering 60 unique snapshots, sequences 1–60. Sequences 1–59 were each seen twice with matching readings. Sequence 60 was seen once. Reported ages ranged from 819 to 1,921 ms. |
| Optical reporting | 118 complete reading, status and timing groups, sequences 2–119. The final sequence 120 is incomplete and excluded. Each complete reading reports all three channels current. |
| Errors | Zero reported communication errors, acquisition failures, deadline misses, skipped releases, mutex timeouts, ownership errors and system faults in the counted records. |
| Environmental range | 27.20–27.58 °C and 55.98–57.17% RH. The exact AHT part remains unconfirmed. |
| Optical range | ALS 0–69 counts and an estimated 0.00–24.15 lux. Proximity 0–1,023 counts and IR 0–12 counts. Zero reported ALS saturation or proximity or IR overflow. |

The log shows repeated shade and exposure response. For example, sequences 30–36 and 42–48 stayed at or below five ALS counts and were each followed by readings of at least 60 counts. These are descriptive ranges used to find transitions in the capture. The object flag was active in 14 complete groups, clustered at sequences 61–65, 70–74 and 80–83, with intervening returns to zero. This supports repeatable target introduction and removal. Proximity reached raw code 1,023 without a reported overflow. The lux estimate remains provisional and the object flag indicates the device threshold state. The test provides no illuminance calibration or evidence of human occupancy.

## Heap, stack and I2C2 timing

| Observable | Post-reset minimum or range | Pre-reset minimum or range |
|---|---:|---:|
| Free and minimum-ever free heap | 24,512 B throughout | 24,512 B throughout |
| Environmental stack high-water headroom | 1,020 B | 1,020 B |
| Optical stack high-water headroom | 1,464 B | 1,448 B |
| Health reporter stack high-water headroom | 1,680 B | 1,672 B |

The heap reservation was 32,768 B. The reported stack values are the minimum remaining bytes seen for each task in the indicated observation segment. They describe this measured workload.

Every complete post-reset optical group reported `wait=0 held=6 held_max=2 io=0 ticks`. All 118 companion status records reported `lock=0` and `to=0`. In `optical_task.c`, the task clears these timing accumulators for each attempt. `wait` sums elapsed ticks across acquire calls. `held` sums elapsed ticks from successful acquisition to the tick sampled just before release. `held_max` is the largest such interval in that attempt. `io` sums elapsed ticks around hardware wrapper calls. Each normal poll has a mode read and three low/high pairs. Each pair keeps the lock through its inter-register STOP guard, which requests two ticks, consistent with the observed 6 total and 2 maximum. At 1 kHz the reported I/O fell below the tick resolution of each timed call. Physical wire time and contention cannot be inferred from zero ticks. [Optical timing code](../src/optical_task.c#L29)

## Closure and next checkpoint

Step 2.6E.3A closes for the observed startup, sensor response and 118-second continuity scope. Physical automatic I2C2 recovery remains inconclusive because the stuck-bus condition was absent. Contention, ownership handoff, priority inheritance and the future 100 ms IMU deadline remain open.

**GO for implementation of the Step 2.6E.3B isolated diagnostic after separate authorization.** The plan uses controlled task scheduling and a separate test mutex while the existing acquisition tasks continue. Concurrent optical and IMU target execution remains gated. [Step 2.6E.3B plan and acceptance criteria](../documentation/INTEGRATED_FIRMWARE_DESIGN.md#step-26e3b-target-contention-diagnostic-plan)

This review used the saved logs, Python parsing and SHA-256 checks, source inspection, and Git whitespace and byte-preservation checks. Firmware, host tests, and build configuration were unchanged.
