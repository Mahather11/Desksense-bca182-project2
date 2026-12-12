# Phase 1 Step 1.8: LED and UART diagnostic hardware procedure

**Status: USER-RUN; CONTINUITY EVIDENCE PASSES FOR DIAGNOSTIC FOUNDATION (STEP 1.9A).** The new capture demonstrates a fresh startup banner followed by 120 consecutive one-second records through the 120-second runtime mark. LED operation is user-reported; precise timing is not instrument-measured. No physical operation occurred during this review. The original upload transcript and physical board-marking record are not present.

## Scope and safety

This test validates only the Step 1.7 diagnostic image on the RT-Spark HW1.1
STM32F407ZGT6 target. It does not validate sensors, Wi-Fi, the LCD, or any
application-level monitoring behavior. Confirm the physical board revision and
pin mapping against `documentation/PIN_MAPPING.md` first. The user reports COM5 ST-Link VCP enumeration and diagnostic execution; the preserved UART capture supports runtime execution. The original SWD/upload transcript and physical MCU/board markings are not present.

Uploading writes a new application image and may erase the flash sectors that
contain the existing application. Preserve or separately back up any firmware
that must be retained. Do not issue a chip erase. Stop if the target identity,
board revision, wiring, or serial port is uncertain.

## Commands

Run these from the DeskSense project root in PowerShell. Close any existing
serial monitor before starting upload.

```powershell
python -m platformio device list
python -m platformio run -e desksense_hw11 -t upload
python -m platformio device monitor -e desksense_hw11 -p COM5 -b 115200
```

The first command should identify the expected ST-LINK Virtual COM Port. The
upload command is included as an instruction for a later, separately authorized
hardware session; it was not run during Step 1.7. The monitor command opens COM5
at 115200 baud.

## Test procedure

1. Confirm the board is the intended RT-Spark HW1.1 target and the ST-LINK USB
   connection enumerates COM5. Record the observed board and debugger markings.
2. Build the image first with `python -m platformio run -e desksense_hw11`.
   This build has already passed for Step 1.7; the board operation remains
   separate.
3. Close serial monitors, then upload using the command above only after the
   hardware action is authorized. Do not issue a separate reset command; the
   upload tool may reset the target as part of programming.
4. Start the serial monitor. Capture the complete boot banner and at least 60
   consecutive one-second diagnostic records. Do not press buttons or connect
   other peripherals during this test.
5. Observe the red and blue LEDs from boot through the capture interval. Red
   PF12 is active-low and should toggle every 250 ms. Blue PF11 is active-low
   and should toggle every 1000 ms. Both outputs are initialized OFF before
   GPIO output mode is enabled.
6. Check that `a` advances about four counts per second and `b` about one count
   per record. Check `rtDelta` and `halDelta` against the 1000 Hz clocks. Record
   the reported free/minimum FreeRTOS heap, byte-converted task stack high-water
   marks, and `fault` value for every record.
7. Stop and mark the run FAIL or INCONCLUSIVE if output polarity is wrong, the
   banner is corrupt, task counters stall, a fault occurs, heap/stack values are
   missing or nonsensical, or the MCU repeatedly restarts. Do not infer physical
   timing accuracy from compile evidence or one short observation.
8. Save the raw monitor log with the date, board marking, firmware source
   revision, operator, test result, and any anomalies. Redact personal paths and
   unrelated serial data before adding evidence to the repository.

## Expected serial fields

The startup banner identifies `DeskSense DIAG-1.7`, `STM32F407ZGT6`, CubeF4 and
HAL versions, FreeRTOS version, configured HSE/PLL values, actual clock source
and status, SYSCLK/HCLK/APB1/APB2 frequencies, HAL TIM6 1 ms timebase, and RTOS
tick frequency. At the configured PLL rate, expected clock values are SYSCLK
168 MHz, HCLK 168 MHz, APB1 42 MHz, and APB2 84 MHz; these are expectations to
compare with the captured banner, not measured board results.

Each task record contains RTOS/HAL tick values and unsigned elapsed deltas, Task A/B counters, current/minimum FreeRTOS heap bytes, task stack high-water bytes, and fault code. Captured values and their limits are summarized below; clock fields are firmware-reported, not independent measurements.

## Evidence record

| Item | Result |
|---|---|
| Board revision / MCU marking | User identifies RT-Spark HW1.1; physical markings/photo not recorded |
| ST-LINK / COM port | User reports ST-Link and COM5 VCP, VID:PID 0483:374B; no fresh enumeration or probe in Step 1.9 |
| Upload | User-reported successful; original upload transcript absent |
| UART boot banner | Captured; exact lines transcribed below |
| PF12 red LED behavior | User reports visible diagnostic operation; timing not instrumented |
| PF11 blue LED behavior | User reports visible diagnostic operation; timing not instrumented |
| Task counters, heap, stack, and fault telemetry | New continuity capture: 120 post-banner records; earlier capture analyzed separately below |
| Overall result | PASS for diagnostic-foundation scope: new capture has one banner and 120 continuous post-banner records through 120 seconds; broader assignment requirements remain open |

## Earlier Step 1.9 capture results (historical; preserved separately)

### Captured startup banner

```text
DeskSense DIAG-1.7 MCU=STM32F407ZGT6 CubeF4=1.28.3 HAL=0x01080500 FreeRTOS=V10.3.1
CLK_CFG=HSE8MHz_PLL(M8,N336,P2,Q7) src=PLL status=OK SYSCLK=168000000 HCLK=168000000 APB1=42000000 APB2=84000000 Hz
HAL_TICK=TIM6_1ms_IRQ15 FreeRTOS_TICK=1000Hz
```

The banner is firmware-reported configuration/status: it reports PLL as the clock source and expected 168/168/42/84 MHz values. No independent frequency measurement was performed.

### Raw capture analysis

- The capture is 48,542 bytes with SHA-256 `4c41c2d8033a6d4c5e1a20ecd9095bf658d39538abdf533954da809a7cf59e23`. A strict field parser found 368 valid diagnostic records and one captured banner.
- Every parsed record has `rtDelta=1000`, `halDelta=1000`, `fault=0`, `heapFree=13240B`, `heapMin=13240B`, and `stackA=660B`. `stackB` is 1100B or 712B. All satisfy `b=rtTick/1000` and `a=4*b-1`.
- The longest contiguous run is 220 records from `rtTick=27000` through `rtTick=246000`, spanning 219 seconds. Other segments: 13 records (249000-261000), 126 records (5000-130000), and 9 records (1000-9000). The captured startup banner precedes the final 9-record segment; the separate 220-record stream occurs earlier. Thus the file shows both banner and long-run output, but not a single captured boot followed by 60 records.
- The raw file shows a two-record gap between ticks 246000 and 249000 (247000/248000 absent). The supplied summary reports 320 records and a 172-record longest run; both differ from the raw file. This is a host-capture discrepancy, not proof of device-side loss.
- The counter decrease from 261000 to 5000 has no captured startup banner at that boundary; its cause is unknown. A later captured startup banner immediately precedes the 1000-tick segment and is consistent with the user-reported manual reset.
- User reports visible red/blue LED operation. The capture does not measure LED cadence or independently prove active-low polarity.

### Runtime memory interpretation

- Configured FreeRTOS heap: 16,384 bytes. Logged current and minimum free heap are both 13,240 bytes at every sample: 3,144 bytes reported allocated/in use and about 80.8% reported free during this diagnostic workload.
- Task A configured stack: 768 bytes; reported high-water free: 660 bytes.
- Task B configured stack: 1,536 bytes; high-water free ranged from 1,100 bytes to 712 bytes. The minimum observed is 46.4% of the configured Task B stack. These readings cover only the diagnostic tasks and do not predict margin after adding application tasks or drivers.

### Manual commands and recovery

Configured PowerShell commands:

```powershell
python -m platformio run -e desksense_hw11 -t upload
python -m platformio device monitor -e desksense_hw11 -p COM5 -b 115200
```

These are the documented commands, not a recovered transcript of the user's actual upload. Uploading can replace application flash sectors. A Git commit is not a backup of firmware on the board. Recovery requires rebuilding and manually re-uploading a known source revision; if the prior image had no available source/build, Git alone cannot restore it. Do not use chip erase as a recovery step.

### Earlier Step 1.9 acceptance status (historical capture)

That earlier file did not conclusively demonstrate the startup-to-60-record criterion because only nine records followed its captured banner. This historical result is superseded for diagnostic continuity by the separate Step 1.9A capture below. Physical board/MCU markings, upload transcript, independent clock accuracy, and later application behavior remain unverified.


## Step 1.9A boot-continuity follow-up

**Evidence:** `verification/evidence/phase1-step1.8-boot-continuity.txt`

A programmatic parser found 126 lines and 121 diagnostic records total. One initial record (`rtTick=138000`) precedes the new banner and belongs to an earlier runtime; it is excluded. There is one startup banner at lines 3-5 followed by exactly 120 records from `rtTick=1000` through `rtTick=120000`. The first-to-last sample span is 119 seconds; the final runtime tick is 120 seconds after startup. This demonstrates the requested two-minute run. All 119 adjacent RTOS and HAL intervals are exactly 1,000 ms; there are no missing records, repeated banners, tick restarts, or gaps in the post-banner segment. The file has one serial-open and one close marker.

The banner reports STM32F407ZGT6, PLL source/status OK, SYSCLK/HCLK 168 MHz, APB1 42 MHz, APB2 84 MHz, HAL TIM6 1 ms on IRQ15, and FreeRTOS tick 1,000 Hz. These are runtime-reported values, not independent frequency measurements.

| Measure | New capture result |
|---|---|
| Total valid records | 121, including one pre-banner record from an earlier segment |
| Post-banner records | 120; ticks 1,000-120,000 |
| Missing records / anomalous intervals | 0 / 0; all 119 intervals are 1,000 ms |
| RTOS/HAL tick values | rtTick 1,000-120,000; halTick 1,022-120,022; constant 22-tick offset |
| Task A | a=3-479; +4 per record; `a=4*b-1` throughout |
| Task B | b=1-120; +1 per record |
| Heap | heapFree=heapMin=13,240 B throughout (80.8% of configured 16,384 B) |
| Stack high-water | Task A 660 B of 768 B; Task B 1,100 B initially then 712 B of 1,536 B |
| Fault codes | Zero in all 120 post-banner records |
| Unexpected reset in test segment | None observed |

Task A retains 85.9% of its configured stack free; Task B minimum free high-water is 46.4%. These figures support only the current diagnostic workload. The pre-banner record is not a test reset; the counter restart occurs at the captured startup banner.

The diagnostic-foundation acceptance criteria pass. LED visibility remains user-reported, with no instrumented cadence measurement. Exact physical board revision/MCU markings and the original upload transcript are unavailable. PLL and bus values are firmware-reported; oscillator accuracy is not independently measured. The full-system 30-minute reliability run remains a Phase 6 requirement and is NOT TESTED; it does not block this diagnostic-scope closure.

The previous capture remains at `verification/phase1-step1.8-hardware-serial.txt`. The requested `verification/evidence/phase1-step1.8-hardware-serial.txt` path is absent. Earlier capture counts above are historical and were not combined with the new result.
