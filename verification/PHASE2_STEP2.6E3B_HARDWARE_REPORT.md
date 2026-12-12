# Step 2.6E.3B hardware verification report

**Functional PASS. Observation-duration disposition pending.** The saved target capture satisfies the functional contention and sensor continuity checks. It reaches uptime 63 seconds against the planned minimum of 65 seconds. The 16 complete post-verdict health records exceed the required ten. Recommend accepting this run without repetition, subject to project owner authorization and any applicable instructor requirement. The original procedure remains the acceptance reference. [Hardware procedure](PHASE2_STEP2.6E3B_HARDWARE_TEST.md)

## Programming and evidence preservation

The ST-LINK transcript names `desksense_step2_mutex_contention`. It records programming completion, `Verified OK`, target reset, and `SUCCESS` in **3.776 seconds**. The report shows **36,916 B SRAM** and **31,468 B flash**. The PowerShell `NativeCommandError` associated with OpenOCD stderr remains in the transcript. The subsequent OpenOCD and PlatformIO success records establish that the upload completed. [Upload transcript](evidence/phase2-step2.6e3b-contention-upload.txt)

| Original and preserved evidence | Bytes | Original SHA-256 | Preserved SHA-256 |
|---|---:|---|---|
| `logs/step2.6e3b-contention-upload.txt` → `phase2-step2.6e3b-contention-upload.txt` | 5,350 | `29a5382cc1c9e734111fda035a6c1a82c54ca79451c08354d0a82040655faabf` | `29a5382cc1c9e734111fda035a6c1a82c54ca79451c08354d0a82040655faabf` |
| `logs/device-monitor-261212-232312.log` → `phase2-step2.6e3b-contention-serial.log` | 56,110 | `5f99a40ccdea52c3f7832371431ea1fcb6aa34ede9d75b895cb664f4e2bbdbdc` | `5f99a40ccdea52c3f7832371431ea1fcb6aa34ede9d75b895cb664f4e2bbdbdc` |

Both original hashes match the supplied values. Copies preserve the byte streams, including the upload's UTF-16LE BOM and 55 CRLF delimiters and the serial log's UTF-8 and 530 CRCRLF delimiters. Python analyzed the CRCRLF sequences as single record separators. An LF-only serial representation would be 55,050 B with SHA-256 `03f99112c5bbd7d293b52d25f8bbe4fb5347057fd8ff463c58cef04216159b39`. This representation was used only for comparison. A temporary Git index and object directory verified identical blobs and checkout bytes under `core.autocrlf` values `true`, `input`, and `false`. Existing Git attributes sufficed. A decoded scan found no credentials, personal absolute filesystem paths, or unique hardware identifiers. [Serial evidence](evidence/phase2-step2.6e3b-contention-serial.log)

## Independent diagnostic verification

A separate Python parser checked every complete event against the expected ordering, effective priority, mutex result, timing field, and protected counter. It verified the trace sequence closes cleanly before comparing the decoded results with the firmware summary. All 200 events are consecutive, 1–200, with exactly 20 in each of ten repetitions. Every repetition had four successful takes and four corresponding gives. Protected counter values 1–40 matched the expected values. No ownership error, counter error, unexpected error, overflow, or suppressed event was reported.

- **Handoff and priority inheritance.** All ten runs observed B blocked and M ready while A held the test mutex at effective priority 4. A left the protected region before B entered it. M ran at priority 3 after A left. A reported priority 1 after giving the mutex. B confirmed ownership again after A's give returned and then released. This accounts for ten successful handoffs, ten inheritance observations, and ten handoff restorations.
- **Rejections and retry.** All ten recursive takes returned 4 (`I2C2_MUTEX_ALREADY_OWNED`) and all ten non-owner releases returned 7 (`I2C2_MUTEX_OWNER_MISMATCH`). All ten zero-wait attempts returned 6 (`I2C2_MUTEX_TIMEOUT`) with zero elapsed ticks. All ten 50-tick attempts returned 6 after 50 ticks. Minimum, median, and maximum were each 50 ticks. A still owned the mutex and reported priority 1 following each timed rejection. B succeeded after each release, bringing the totals to ten retries and twenty priority restorations.
- The firmware's final `PASS` and its aggregate counts match the independent trace review. Zero reported elapsed ticks on the successful handoff or retry paths indicate that the sampled start and end were in the same tick. The blocked state and measured priority are the handoff evidence.

| Repetition | Event sequence | Generation interval (ticks) | Timed request → timeout (ticks) | Protected counter |
|---:|---:|---:|---:|---:|
| 1 | 1–20 | 12,000–12,052 | 12,002 → 12,052 | 1–4 |
| 2 | 21–40 | 13,001–13,052 | 13,002 → 13,052 | 5–8 |
| 3 | 41–60 | 14,001–14,052 | 14,002 → 14,052 | 9–12 |
| 4 | 61–80 | 15,001–15,052 | 15,002 → 15,052 | 13–16 |
| 5 | 81–100 | 16,001–16,052 | 16,002 → 16,052 | 17–20 |
| 6 | 101–120 | 17,001–17,052 | 17,002 → 17,052 | 21–24 |
| 7 | 121–140 | 18,001–18,052 | 18,002 → 18,052 | 25–28 |
| 8 | 141–160 | 19,001–19,052 | 19,002 → 19,052 | 29–32 |
| 9 | 161–180 | 20,001–20,052 | 20,002 → 20,052 | 33–36 |
| 10 | 181–200 | 21,001–21,052 | 21,002 → 21,052 | 37–40 |

Event generation ran from tick 12,000 through 21,052. The buffered trace was sent with health cycles 22,000–46,000, the count summary followed in the 46,000 cycle, and the verdict followed in the 47,000 cycle. The health ticks identify the associated reporting cycle. They do not timestamp individual UART bytes.

## Startup, continuity and runtime resources

The two pre-reset health records are at ticks 77,000 and 78,000. They include two environmental reports for sequence 39 and two optical groups for sequences 78–79. The subsequent startup banner and tick rollover to 1,000 define the reviewed run. I2C2 reported initialization and idle success with both lines high, BUSY clear, and no recovery. There was no subsequent reset in the reviewed segment.

| Post-reset check | Independently reproduced observation |
|---|---|
| Health | 63 consecutive records, RTOS ticks 1,000–63,000 and HAL ticks 1,040–63,040. RTOS and HAL deltas were 1,000 ticks. The first-to-last span was 62 seconds. |
| Environmental | 63 complete valid reports, 32 unique snapshots, sequences 1–32. Sequences 1–31 repeated with matching measurements. |
| Optical | 63 complete reading, status, and timing groups, sequences 2–64. All three channels remained current. |
| Continuity across test | Eleven health records strictly before the first event. Sixteen consecutive health records after the verdict, ticks 48,000–63,000. |
| Errors | Zero reported communication errors, acquisition failures, deadline misses, skipped releases, production mutex timeouts, or system faults. |
| Production optical timing | Every report showed `wait=0 held=6 held_max=2 io=0 ticks`. Zero I/O ticks reflects call timing at 1 kHz resolution. |

Free and minimum-ever free heap were both **21,048 B** out of **32,768 B**, leaving **11,720 B** allocated. The Step 2.6E.3A comparison showed 24,512 B free, so the observed allocation increase was **3,464 B**. Post-reset minimum reported stack headroom was **1,020 B environmental**, **1,464 B optical**, and **1,552 B health reporter**. The two pre-reset records report the same free heap and headroom values. The capture has no individual diagnostic-task high-water measurements.

## Disposition and next checkpoint

This is a functional hardware pass with a documented **two-second shortfall** against the 65-second uptime requirement. Full procedural acceptance remains subject to the owner's recorded disposition and applicable instructor criteria. The test presents no functional reason to repeat the completed run.

**GO for Step 2.6E.4 software implementation when separately authorized.** The Step 2.6E.3B trace establishes contention and priority inheritance on the separate diagnostic mutex. Concurrent physical I2C2 timing, the IMU's 100 ms deadline and automatic bus recovery remain open. The AHT part identification and AP3216C lux calibration are also unresolved. [Step 2.6E.4 implementation plan](../documentation/INTEGRATED_FIRMWARE_DESIGN.md#step-26e4-motion-acquisition-plan)

The review used the preserved logs, Python parsing and hashes, source inspection, and temporary Git round-trip checks. The existing 2,560 host assertions and ten-build verification remain on record. [Software evidence](evidence/phase2-step2.6e3b-contention-build.txt)
