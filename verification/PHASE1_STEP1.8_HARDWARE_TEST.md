# Phase 1 Step 1.8: LED and UART diagnostic hardware procedure

**Status: NOT RUN.** This document is a manual procedure only. No upload, flash,
erase, reset, debug probe, or serial device access was performed while preparing
it. Review and separately authorize hardware execution before using the upload
command.

## Scope and safety

This test validates only the Step 1.7 diagnostic image on the RT-Spark HW1.1
STM32F407ZGT6 target. It does not validate sensors, Wi-Fi, the LCD, or any
application-level monitoring behavior. Confirm the physical board revision and
pin mapping against `documentation/PIN_MAPPING.md` first. The project evidence
currently establishes COM5 enumeration only; it does not establish SWD
communication or board execution.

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

Each task record contains RTOS/HAL tick values and unsigned elapsed deltas,
Task A/B counters, current and minimum FreeRTOS heap bytes, Task A/B stack
high-water bytes, and fault code. Runtime heap and stack margins must be judged
from actual logs; no hardware values are available yet.

## Evidence record

| Item | Result |
|---|---|
| Board revision / MCU marking | NOT RECORDED |
| ST-LINK / COM port | NOT TESTED in this task |
| Upload | NOT RUN |
| UART boot banner | NOT TESTED |
| PF12 red LED behavior | NOT TESTED |
| PF11 blue LED behavior | NOT TESTED |
| Task counters, heap, stack, and fault telemetry | NOT TESTED |
| Overall result | NOT TESTED |