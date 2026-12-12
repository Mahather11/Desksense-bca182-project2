# Step 2.5 ICM20608-G physical diagnostic procedure

**Status.** Programming verification, powered restart trials, and the three buffered cold-start trials pass for the isolated project-level scope. Live UART startup capture remains the published alternative. Project-owner authorization permits buffered evidence; no instructor approval artifact is evidenced. Physical automatic bus clear remains INCONCLUSIVE. [Final report](PHASE2_STEP2.5_FINAL_REPORT.md)

## Optional one-second view

For live observation, build and upload the separate readable profile. The normal startup lines are followed by `REPORT_MS=1000 MODE=SUMMARY`. The 100 Hz sensor rate, 100 ms acquisition interval and motion confirmation are shared with the full-rate profile.

```powershell
python -m platformio run -e desksense_step2_icm20608_readable
python -m platformio run -e desksense_step2_icm20608_readable -t upload
python -m platformio device monitor -e desksense_step2_icm20608_readable -p COM5 -b 115200 --filter log2file
```

Illustrative summary only. The motion event in this example occurred earlier in the interval and cleared before the last reading.

```text
ODR_HZ=100 POLL_MS=100
REPORT_MS=1000 MODE=SUMMARY
summary end_ms=<tick> accel_g=(0.010,-0.015,0.998) gyro_dps=(0.252,-0.168,0.084) accel_mag_g=0.998 gyro_mag_dps=0.314 motion=0 peak_accel_g=1.055 peak_delta_g=0.145 peak_gyro_dps=21.200 event=1 motion_seen=1 valid=1 ok=10 invalid=0 comm_errors=0 error=NONE bus=OK
```

- `end_ms` is the end tick of the summarized interval. `accel_g`, `gyro_dps`, the magnitudes, `motion` and `valid` describe the last attempted sample. An invalid last reading gives `NA` for current values and motion.
- The peaks use all valid readings in the interval. `peak_delta_g` is the largest absolute deviation from 1 g. When no readings are valid, all peaks show `NA`.
- `event=1` records an inactive-to-active transition. `motion_seen=1` records any active sample, including motion that began in a previous interval.
- `ok` and `invalid` count acquisition attempts. `comm_errors` counts individual failed I2C register reads, including retries that recovered. `error` and `bus` show the most recent failed acquisition in that interval. If every acquisition succeeded, they read `NONE` and `OK` even when an internal retry was needed.

Use the full-rate `desksense_step2_icm20608` commands below for the formal Step 2.5 capture, per-sample timing, raw counts and stationary statistics. When switching profiles, close the monitor before uploading again.

## Objective and setup

Verify the address and candidate identification result, valid six-axis and die-temperature reports, response to gravity and movement, return to rest, recovery after RESET, and at least 120 seconds of uninterrupted valid acquisition. Use the onboard sensor with no external wiring. Place the board on a stable nonconductive surface. Support it during gentle movements and avoid cable strain, dropping, striking or touching exposed electrical components.

From the DeskSense repository in PowerShell, close any existing serial monitor before upload. ST-LINK writes the diagnostic to the board and replaces the image currently in flash.

```powershell
python -m platformio run -e desksense_step2_icm20608
python -m platformio run -e desksense_step2_icm20608 -t upload
python -m platformio device monitor -e desksense_step2_icm20608 -p COM5 -b 115200 --filter log2file
```

Save the upload transcript including programming and verification. PlatformIO writes the serial log locally. Keep the original in ignored storage. Record the test setup, operator actions, serial sequence boundaries and firmware Git revision or binary SHA-256. Retain sanitized evidence separately from previous captures. Remove personal directory prompts and unique device identifiers before sharing evidence, and document any redaction.

## Expected output

The startup values below are software expectations. Angle-bracket fields represent measurements and timestamps to capture from hardware.

```text
DeskSense PHASE2-STEP2.5 ICM20608 diagnostic
ADDRESS=0x68
I2C2_INIT=OK SCL=PF1 SDA=PF0 BUS_CLOCK_TARGET=100000
I2C2_IDLE=OK scl_high=1 sda_high=1 busy=0
PROBE=ACK attempts=1
WHO_AM_I=0xAF EXPECTED=0xAF ID_CHECK=PASS
SENSOR_INIT=OK ACCEL_RANGE_G=2 GYRO_RANGE_DPS=250 GYRO_DLPF=6 ACCEL_DLPF=6
ODR_HZ=100 POLL_MS=100
seq=1 uptime_ms=<tick> valid=1 ax_raw=<counts> ay_raw=<counts> az_raw=<counts> gx_raw=<counts> gy_raw=<counts> gz_raw=<counts> temp_raw=<counts> ax_g=<g> ay_g=<g> az_g=<g> gx_dps=<dps> gy_dps=<dps> gz_dps=<dps> die_c=<degC> accel_mag_g=<g> gyro_mag_dps=<dps> motion=<0-or-1> clipped=0 error=NONE bus=OK
```

`seq` counts every acquisition attempt. `uptime_ms` is the HAL tick at completion of acquisition, before the row is formatted and transmitted. `ODR_HZ` is the configured nominal sensor rate and `POLL_MS` is the nominal host interval. The raw fields are signed counts. Scaled fields show g, degrees/s and diagnostic die °C. `motion` reports the provisional filtered event. `valid=0` means converted values and motion are unavailable. Clipped rows preserve raw counts and set `clipped=1`. Transport failures show `NA` for raw fields and preserve the bus error code. A wrong ID reports its actual value then stops before configuration. Record any startup failure or repeated acquisition error.

## Operator sequence and analysis

1. Start the monitor. If it missed startup, record that fact and use the physical RESET while monitoring. Confirm the full startup sequence, profile and continuing acquisition.
2. Let the board settle in a supported orientation. Use 20 seconds of contiguous valid stationary records. For each of the six scaled axes and both magnitudes, calculate arithmetic mean and sample standard deviation with the `n−1` divisor. Record count and start/end sequence and tick. Treat the three signed gyro means as zero-rate bias estimates. Screen for mean acceleration magnitude 0.85–1.15 g, each absolute gyro mean ≤8 degrees/s, and `motion=0` once settled. The gravity window is a preliminary allowance for uncalibrated bench handling, bias and scale. The gyro window gives margin around the datasheet's ±5 degrees/s initial zero-rate tolerance and requires a stable supported board. These checks provide coarse responsiveness evidence.
3. Gently move the supported board between distinct resting orientations. Wait for settling and take at least 5 seconds of valid data per pose. Compare signed axis means and verify that the gravity component shifts to a different axis or reverses sign as expected for the chosen poses. Reapply the magnitude screen at rest. Record which way the board faced. Axis-to-board mapping is a test result.
4. Slowly rotate the supported board about a chosen axis, then reverse direction. Verify repeatable signed gyro excursions above its measured rest bias and noise, with sign reversal and return toward zero when movement stops. Repeat on a second axis if practical. Use recorded axis values rather than inferring motion from the event bit alone.
5. Repeat a controlled movement with excursions comfortably above the published enter thresholds for at least two logged samples. Verify that motion asserts and then clears after three consecutive samples below both exit thresholds at rest. Record any missed or false events. A very slow rotation can exercise gyro response without meeting the provisional event threshold.
6. With the monitor running and the board supported at rest, press RESET once. Verify a new startup banner, ID/configuration success and sequence restarting at 1. Mark the intentional reset boundary.
7. After reset, save at least 120 seconds of consecutive valid acquisition measured by last minus first `uptime_ms`. At about 10 Hz this is roughly 1,201 records. Confirm consecutive sequence numbers, increasing ticks, `valid=1`, `clipped=0`, `error=NONE`, and no intervening banner or reset. Report observed interval minimum, median and maximum, missing records, invalid rows and any capture gaps. Investigate sustained deviations from roughly 100 ms or gaps over 200 ms. Exact sample spacing is not a hardware specification.

Save a future upload transcript and serial capture under `verification/evidence/` using distinct Step 2.5 filenames. Include boundary records or a note identifying orientation, motion, stationary and reset portions. Archive private originals outside tracked paths.

## Acceptance

- **PASS** requires recorded programming verification, complete startup and candidate ID evidence, valid scaled and raw readings, repeatable stationary/orientation/gyro and motion results, manual reset recovery, and a contiguous 120-second valid segment.
- **PARTIAL** applies when working behavior is visible but a required test or evidence segment is missing or inconclusive.
- **FAIL** applies to a reproduced identity mismatch, configuration or acquisition failure, implausible stationary or motion response under the specified setup, or repeated gaps or resets during a properly executed continuity run.

A matching ID leaves the exact physical marking open. Pass criteria address practical bench responsiveness and continuity. Calibrated accuracy, electrical timing, interrupt behavior, combined sensor operation and long-duration reliability are separate verification work.

## Step 2.5D cold and warm reset verification

Use the readable profile and log command above for manual observation. Record the exact build or binary SHA-256. Keep the earlier continuity and motion captures as historical evidence and save these trials separately.

1. Perform three cold starts by removing and restoring board power. Start a single serial monitor, allowing for USB re-enumeration, and record the startup banner, initial idle state, successful probe, identity and startup through at least ten summaries on each trial. If monitoring misses the actual cold startup banner, mark that trial incomplete and repeat with serial capture available at power-up. An access-denied message from Windows is a serial connection issue. Close other monitors before reconnecting and do not count a port error as an I2C failure.
2. With the board powered and acquiring, press the physical RESET button once per trial. Perform 20 trials at varying times relative to the sample output, keeping the monitor open throughout. Record the initial I2C state, any recovery line, identity check, and at least ten summaries after each reset. Distinguish idle starts, successful recoveries, failed recoveries, and missed serial evidence.
3. After any actual successful recovery, keep the image and power state unchanged and log at least 120 seconds of acquisition. On the readable image check successive 1,000 ms window boundaries, sensible stationary values, no invalid samples or communication errors, and no unexpected resets. Gently exercise motion once in a separate response segment. For formal per-sample evidence use `desksense_step2_icm20608`, repeat the reset trials as needed to observe actual recovery in that profile, and apply the full-rate continuity procedure above.
4. On failure, save the complete startup and recovery line before any power cycle. Record whether a subsequent ordinary cold startup restores operation. Do not bridge or force the I2C pins during this procedure.

Illustrative diagnostics. The successful example assumes SDA released after three clear clocks.

```text
I2C2_IDLE=LINES_LOW scl_high=1 sda_high=0 busy=1
I2C2_RECOVERY=OK trigger=SDA_LOW cause=OK pulses=3 stop=1 scl_high=1 sda_high=1 busy=0
PROBE=ACK attempts=1
WHO_AM_I=0xAF EXPECTED=0xAF ID_CHECK=PASS
SENSOR_INIT=OK ACCEL_RANGE_G=2 GYRO_RANGE_DPS=250 GYRO_DLPF=6 ACCEL_DLPF=6
ODR_HZ=100 POLL_MS=100
REPORT_MS=1000 MODE=SUMMARY
```

The cold boot normally prints `I2C2_IDLE=OK scl_high=1 sda_high=1 busy=0` and proceeds directly to the probe. A fault that disappears before recovery is entered prints `NOT_NEEDED` with idle readings. A controller-only recovery with both pins released normally reports `trigger=CONTROLLER_BUSY pulses=0 stop=0`. Permanent SDA low reports `FAILED cause=SDA_HELD_LOW` after at most nine clear clocks. If SCL stays low from the start, expect `FAILED cause=SCL_HELD_LOW pulses=0 stop=0`. If reinitialization leaves the controller busy, expect `FAILED cause=BUSY` with both pins high. Failure stops startup before the address probe and no measurement follows.

Accept physical SDA recovery only if a genuine low-SDA start is observed, the recovery reports successful clearing with pins high and BUSY clear, identity and initialization pass, and acquisition resumes with the required continuity evidence. Healthy resets alone establish successful normal startup during the trials. If the intermittent fault does not recur, log physical recovery as inconclusive. A reproduced failure remains open.

## Restore the previous verified diagnostic

Close the IMU capture and monitor first. Use the previously verified AP3216C diagnostic when restoring the earlier software state.

```powershell
python -m platformio run -e desksense_step2_ap3216c -t upload
python -m platformio device monitor -e desksense_step2_ap3216c -p COM5 -b 115200 --filter log2file
```

## Step 2.5E buffered cold-start evidence

The coldboot image is a diagnostic addendum, not an automatic replacement for live startup capture.

Build the profile without an upload for software review:

```powershell
python -m platformio run -e desksense_step2_icm20608_coldboot
```

For a manually authorized physical test, close existing monitors, program the coldboot profile, and open COM5 at 115200 baud before or after the cold cycle. The image starts I2C/sensor initialization immediately and never waits for COM5.

Each boot prints a live startup sequence and also retains a RAM boot record marked:

```text
COLDBOOT_RECORD=BOOT_GENERATED_NOT_LIVE
```

The record includes reset flags, I2C2 initialization, idle pin/BUSY state, recovery outcome, address probe, WHO_AM_I, identity, sensor initialization and sensor-ready status. The record is redumped every 30 seconds.

Perform exactly three separate cold trials:

1. Start one COM5 monitor and record or set a unique capture filename.
2. Disconnect target power completely.
3. Restore target power. Do not press NRST as a substitute.
4. Save the startup banner and every `COLDBOOT_ENTRY` line for that boot.
5. Verify the reset-cause entry, I2C idle, 0x68 probe, WHO_AM_I `0xAF`, identity pass and sensor-ready entries.
6. Continue until at least ten complete one-second `summary` rows are captured.
7. Record trial identity, boot timing, capture filename and whether COM5 was available before power restoration.
8. Repeat without changing the coldboot firmware or sensor behavior.

Each trial is complete only if:

- The boot record is complete and internally chronological.
- Reset/source flags are present before reset flags are cleared.
- No startup stage is missing or hardcoded.
- I2C2 and sensor initialization are actual observed results.
- At least ten complete one-second summaries follow the same boot.
- At least 100 ms acquisition behavior remains present in the underlying diagnostic.

If COM5 was not available before power restoration, the retransmitted boot record is still boot-generated RAM evidence. It is not a live UART startup capture.

Buffered evidence is authorized for project-level acceptance by the project owner. It does not claim live-capture equivalence without the stated project approval, and it does not claim instructor approval. Live startup capture remains available as the original alternative.

Do not induce an I2C fault, force pins low, or add delay between startup and sensor initialization. Any genuinely low-SDA startup remains separate from this evidence and physical recovery remains INCONCLUSIVE until observed and retained.

### Step 2.5E final hardware result

The coldboot image was verified by ST-LINK in 3.978 seconds; programming and verification completed and the target reset. The result is a three-capture hardware diagnostic:

- Capture A: 57 summaries, 56 s, 564 valid samples, zero invalid/communication errors, two dumps.
- Capture B: 64 summaries, 63 s, 634 valid samples, zero invalid/communication errors, two dumps.
- Capture C: 62 summaries, 61 s, 614 valid samples, zero invalid/communication errors, two dumps.
- Combined: 183 summaries, 1,812 valid samples, zero invalid/communication errors, six dumps and 42 entries.

All six dumps contain seven chronological entries and zero overflow. Each capture has no missing 1,000 ms summary interval. Underlying per-sample timing was not instrumented and is not claimed.

The actual Capture C file has 17,564 bytes and SHA-256 `0693d4590e9b7743290c68043d881f3a45eda23a8da6980d8f384d6f84964607`. It differs from the previously supplied 17,642-byte / `f07b66f1...` expectation. Both values are not silently normalized.
