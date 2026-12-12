# Phase 2 Step 2.2 - Environmental Candidate Hardware Verification

**Step 2.2C result** — PASS for the preliminary two-minute acquisition test. The operator supplied the physical captures. The review used the saved evidence and reproduced software checks. [Final hardware report](PHASE2_STEP2.2_FINAL_REPORT.md)

## Purpose and limits

This is a manual board test of the isolated AHT candidate diagnostic. The schematic calls U8 AHT21 while the assignment names AHT10. The physical marking is not confirmed, and both devices share address 0x38. The image reports AHT21_CANDIDATE / MODEL=UNCONFIRMED; neither address acknowledgment nor plausible values prove the exact part.

Before proceeding, confirm the board revision/pin mapping and inspect U8 and its documented supply/pull-up arrangement. If U8 identity or electrical compatibility remains uncertain, treat this only as an exploratory diagnostic and do not use its values as product measurements. The firmware sends no reset or calibration-register writes. If the candidate-ready status is absent, it prints NA and retries rather than guessing initialization values.

## Manual PowerShell commands

From the repository root, after reviewing the connected board and current firmware replacement implications:

~~~powershell
python -m platformio run -e desksense_step2_env
python -m platformio run -e desksense_step2_env -t upload
python -m platformio device monitor -p COM5 -b 115200
~~~

The environment uses the configured ST-LINK upload protocol; upload replaces the firmware currently stored on the board. Close the serial monitor with Ctrl+C. To restore the normal diagnostic image manually:

~~~powershell
python -m platformio run -e desksense_hw11
python -m platformio run -e desksense_hw11 -t upload
~~~

No upload command was run during this software task.

## Expected serial behavior

The image uses the existing USART1 diagnostic port at 115200 baud, 8N1. It should begin with:

~~~text
DeskSense PHASE2-STEP2.2 environmental diagnostic
ADDRESS=0x38 PROTOCOL=AHT21_CANDIDATE MODEL=UNCONFIRMED
I2C_INIT=OK SCL=PE0 SDA=PE1
I2C_IDLE=OK
~~~

If the device status passes the AHT21-candidate calibrated-ready predicate, expect:

~~~text
INIT=OK status=CALIBRATED_READY no_init_write
seq=1 uptime_ms=... valid=1 temp_c=... rh_pct=... error=NONE
~~~

Readings are scheduled nominally every two seconds. If the device is not ready, the diagnostic reports an explicit initialization/status error and emits lines such as:

~~~text
INIT=NOT_READY error=INITIALIZATION_REQUIRED_UNSUPPORTED
seq=1 uptime_ms=... valid=0 temp_c=NA rh_pct=NA error=INITIALIZATION_REQUIRED_UNSUPPORTED
~~~

NACK, busy timeout, invalid status, communication failure, and out-of-common-range results remain explicit errors with NA values. The diagnostic does not substitute defaults. An I2C setup/idle or bounded UART/system error selects the existing fatal indicator and stops the diagnostic.

## Suggested extended observation and evidence

1. Record date/time, board revision, visible U8 marking (or unreadable), power setup, firmware environment, and any reference instrument used. Do not infer U8 identity from the 0x38 address.
2. Save the raw serial output. Observe at least ten minutes and note valid/error counts, sequence continuity, unexpected reset banners, and any fatal indication.
3. If readings are valid, compare after thermal settling with a separate reference thermometer/hygrometer if available. Record distance, settling time, and instrument tolerance. This is a comparison, not calibration.
4. Do not heat, cool, wet, touch, or electrically probe the sensor while powered. Do not connect a tool that drives either I2C line high.
5. Preserve the original capture and document any redaction; exclude personal paths, credentials, and unique hardware serials.

## Acceptance interpretation and recorded result

The authorized minimum was 120 seconds for Step 2.2C. The continuous capture spans 121.896 seconds between readings. All 62 records were valid, with no missing sequence or reported error. A separate capture yielded 53/53 valid readings and a joint temperature/humidity peak at sequence 18. The ten-minute suggestion above remains an optional extended observation. See the final report for hashes, capture anomalies and the missing Step 2.2 upload transcript.

- **Software checks:** already PASS for 71 AHT, 48 software-I2C, and 13 diagnostic host checks plus all three clean target builds; see the saved build/test evidence.
- **Candidate-path hardware observation:** requires clean boot, I2C init/idle success, repeated valid readings without unexplained resets, and documented setup. It does not establish exact sensor identity, measurement accuracy, production readiness, or Phase 2 completion.
- **PARTIAL / blocked candidate:** explicit unsupported initialization or repeated NACK/status/busy errors. Do not add initialization commands from memory; obtain the physical model and exact manufacturer protocol first.
- **FAIL:** electrical mismatch, unintended bus drive, uncontrolled reset, or any result inconsistent with the documented pin/supply facts.
