# Step 2.6E.3B target mutex contention test

**Software verification passed. Target verification is pending.** Use the diagnostic profile for one complete reset-delimited capture. It exercises a separate RAM-test mutex while the normal environmental, optical, and health tasks run. [Build evidence](evidence/phase2-step2.6e3b-contention-build.txt)

## Manual upload and serial capture

Run these commands from the DeskSense repository in PowerShell. Close any terminal that already has COM5 open. Preserve the upload transcript and verify ST-LINK programming and `Verified OK` before evaluating the serial log.

```powershell
New-Item -ItemType Directory -Path .\logs -Force | Out-Null
$stamp = Get-Date -Format yyyyMMdd-HHmmss
python -m platformio run -e desksense_step2_mutex_contention -t upload 2>&1 |
    Tee-Object -FilePath ".\logs\step2.6e3b-mutex-upload-$stamp.txt"
python -m platformio device monitor -e desksense_step2_mutex_contention -p COM5 -b 115200 --filter log2file
```

PlatformIO writes `logs/device-monitor-YYMMDD-HHMMSS.log`. Record which log belongs to this run. If the startup banner was missed before the monitor attached, press RESET once with the monitor open. Use one complete run after a single banner. Observe for **at least 65 seconds from that banner and through ten consecutive one-second health records after the final result**, whichever is later. Firmware allows about 12 seconds of baseline reporting before the first repetition. The ten repetitions normally finish around 21 seconds and the trace and result then drain at the normal one-second report cadence. End monitoring with Ctrl+C after collecting the required post-result records.

Preserve the raw files. When archiving a reviewed test, use `verification/evidence/phase2-step2.6e3b-contention-upload.txt` and `verification/evidence/phase2-step2.6e3b-contention-serial.log`. Record raw SHA-256 values and keep any partial lines from reset or UART resynchronization.

## Expected output

The integrated foundation banner and I2C2 startup record appear first. Early normal health, environmental and optical records are followed by the diagnostic banner. The trace arrives after the diagnostic tasks finish. Illustrative excerpts:

```text
DeskSense PHASE2-6B INTEGRATED FOUNDATION MCU=STM32F407ZGT6 HAL=0x01080500 FreeRTOS=V10.3.1 HEAP=32768B ENV=0x38 ENV_MODEL=UNCONFIRMED OPT=0x1E
i2c2 init=OK final=OK scl=1 sda=1 busy=0 recovery=0 pulses=0 stop=0
mutex_start profile=desksense_step2_mutex_contention trial=1 reps=10 warmup_ticks=12000
mutex_diag trial=1 rep=1 seq=5 tick=12001 event=A_INHERITED prio=4 result=0 detail=3 count=65535 expected=65535
mutex_diag trial=1 rep=1 seq=7 tick=12001 event=B_HANDOFF_TAKE prio=4 result=0 detail=0 count=2 expected=2
mutex_diag trial=1 rep=1 seq=9 tick=12001 event=A_RESTORED prio=1 result=0 detail=0 count=65535 expected=65535
mutex_diag trial=1 rep=1 seq=16 tick=12051 event=B_TIMED_OUT prio=4 result=6 detail=50 count=65535 expected=65535
mutex_counts trial=1 expected=10 complete=10 handoff=10 zero=10 timeout=10 timeout_min=50 timeout_max=50 retry=10 inherit=10 restore=20 recursive=10 bad_give=10
mutex_result trial=1 verdict=PASS reason=0 ownership_errors=0 counter_errors=0 unexpected=0 trace=200 overflow=0 suppressed=0
```

The `prio` field is sampled at runtime. For `A_INHERITED`, `detail=3` means B was blocked and M was ready. For `A_TIMEOUT_BLOCKED`, `detail=1` means B was blocked. For `B_OWNER_AGAIN` and `A_TIMEOUT_RESTORED`, `detail=1` confirms current ownership. Request events show the requested ticks. `B_HANDOFF_TAKE`, `B_RETRY_TAKE`, `B_ZERO` and `B_TIMED_OUT` show elapsed caller ticks. `count=65535` means the event does not read or update the protected counter. Result values are the existing mutex enum. The relevant results are 0 OK, 4 already owned, 6 timeout, and 7 owner mismatch.

## Acceptance and stop conditions

1. Require a valid startup and the diagnostic profile banner. Confirm at least ten health records before the first synthetic repetition and ten after the final result. Check the normal one-second health and optical progression and two-second environmental progression during the trial, allowing expected repeated environmental snapshots. There must be no new sensor communication errors, deadlines missed, periods skipped, production mutex timeouts, unexpected resets, or system faults. Record free/minimum-ever heap and the reported sensor and health stack minima for this workload.
2. Require one complete ordered trace of sequence 1–200, with 20 events per repetition and no conflicting repeated records. A UART timeout may leave a partial line or repeating identifier, so retain the raw log and use complete records with matching sequence and payload. Require no trace overflow or suppression.
3. In each repetition require A to own before B waits. The contender must be blocked, M ready and A effective priority 4 at inheritance. Require A's exit before B enters, M to run after the protected boundary, and A to return to priority 1. B must still show ownership after A's give returns. Match the four observed protected counter increments per repetition to the expected values, ending at 40.
4. Require a zero-wait timeout observed in 0–1 tick and a 50-tick timeout observed in **50–52 caller ticks**. This range accommodates tick sampling and short scheduling/interrupt latency. Require A to still own the test mutex and to have returned to priority 1 after the timeout. Require the retry after A releases, recursive-take rejection and non-owner-release rejection. The requested timeout defines a kernel budget and is separate from the observed caller interval.
5. Require the count summary and a final `verdict=PASS`, with ten completed repetitions, ten handoffs, ten zero-wait and timed results, ten retries and inheritance observations, 20 restorations, and zero ownership, counter and unexpected errors. A failed or incomplete capture gives no contention acceptance. Preserve the trace if there is a `FAIL`, a fault or reset, a missing or conflicting event, a timing violation, sensor regression, or no final result by 90 seconds from the banner. Treat those as investigation results before retrying or moving to motion integration.

A qualifying run demonstrates real contention on the diagnostic mutex under the observed workload. The production AP3216C and ICM20608 shared-bus timing and the IMU 100 ms deadline have separate acceptance requirements.
