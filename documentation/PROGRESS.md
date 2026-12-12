# Project progress

**Current milestone:** Phase 1, Step 1.9A - final hardware evidence validation and diagnostic-scope closure.
**Overall status:** PASS for the defined Phase 1 diagnostic foundation. The new user-provided capture validates startup and 120 consecutive one-second diagnostic records through `rtTick=120000`; the target build and 13 host checks pass. This does not complete the broader assignment or DeskSense application.
**Scope boundary:** Documentation and software validation only. No board, USB device, COM port, debugger, upload, erase, reset, or flash operation was performed during this review. Phase 2 remains unstarted.

## Phase checklist

- [x] **Phase 0 — Repository creation:** Existing Git repository, branch, remote, starter files, and clean baseline confirmed.
- [x] **Phase 1 - Diagnostic foundation scope:** Steps 1.2B-1.9A documentation, build/host checks, and startup-to-120-second diagnostic capture are complete. This closure is limited to the diagnostic foundation; assignment-wide hardware/application requirements remain tracked in `PROJECT_REQUIREMENTS.md` and later phase gates.
- [ ] **Phase 2 - Onboard hardware integration:** Not started; no Phase 2 sensor/peripheral application integration.
- [ ] **Phase 3 — Wi-Fi and MQTT communication:** Not started.
- [ ] **Phase 4 — Backend and InfluxDB logging:** Not started.
- [ ] **Phase 5 — Grafana monitoring and control interface:** Not started.
- [ ] **Phase 6 - System testing and reliability:** Not started; full-system reliability and end-to-end verification remain NOT TESTED.
- [ ] **Phase 7 - Documentation and final submission:** Not started; the Step 1.9 review exists, but D1-D5 and the final submission report remain pending.

## Completed in current step

- Inspected current Git branch, status, remote, tracked files, README, and license.
- Confirmed Git 2.55.0.windows.5 and Python 3.14.0 are available.
- Confirmed VS Code 1.150.0 and PlatformIO Core 6.2.0 (`python -m platformio`); standalone `pio`/`platformio` commands are not on PATH.
- Read-only PlatformIO inventory reported `ststm32` 20.0.0, STM32CubeF4 1.28.3, and ARM GCC 1.70201.0. The custom target now builds successfully; physical target compatibility remains only partially established by user-reported Step 1.8 evidence.
- An earlier pySerial enumeration reported no available ports; later user-provided PlatformIO output and the saved capture identify COM5 as the ST-Link VCP and show diagnostic UART output.
- Reconciled the architect-reviewed summary of all eight assignment pages, including requirements, conditional items, the 100-point rubric, and D1–D5.
- Created the project documentation baseline and reconciled the R1–R7 rubric and D1–D5 deliverables.
- Reconciled HW1.1 schematic page 1–10 data: MCU, clocks, debug, software I2C, I2C2, SPI2, I/O, LCD, audio, storage, expansion, and ST-LINK.
- Created [PIN_MAPPING.md](PIN_MAPPING.md) and expanded the schematic-based hardware inventory.
- Recorded open AHT10/AHT21 and RW007 firmware/protocol uncertainties.
- Recorded Git, Python, PlatformIO, VS Code, ST platform, STM32CubeF4, GNU ARM, OpenOCD, and board-manifest audit results.
- Confirmed no upstream RT-Spark board manifest is installed; created and successfully built the project-owned HW1.1 target manifest.
- Initially no ST-LINK or COM port was detected; the later user-provided `python -m platformio device list` result verified COM5: `0483:374B`, STMicroelectronics STLink Virtual COM Port.
- Created custom board manifest `desksense_rtspark_hw11.json`, `platformio.ini`, project HAL configuration, 168 MHz clock module, and minimal `main.c`.
- Initial build validation and clean rebuild both succeeded; Flash 3168 bytes / RAM 44 bytes by PlatformIO report.
- Step 1.5 baseline evidence recorded startup, clock, and HAL symbols before FreeRTOS integration.
- Step 1.6: configured bundled FreeRTOS 10.3.1 GCC ARM_CM4F with heap_4, two fixed-period diagnostic tasks, malloc/stack/assert failure hooks, and a TIM6 HAL timebase separate from FreeRTOS SysTick.
- Step 1.6 clean rebuild passed: PlatformIO RAM 16,788 / 131,072 bytes (12.8%); Flash 7,156 / 1,048,576 bytes (0.7%); no compiler warnings.
- Step 1.6 ELF inspection confirmed SVC, PendSV, SysTick, TIM6_DAC handlers, scheduler/task creation symbols, and Cortex-M4F hard-float ABI; that step was compile-only. Limited Step 1.8 diagnostic runtime evidence is recorded separately below.
- Step 1.7: added modular active-low PF12/PF11 LED control with inactive-high preload, USART1 PA9/PA10 AF7 at 115200 8N1/no flow control, bounded polling transmit, a boot clock/version banner, periodic runtime telemetry, and fail-safe red-ON/blue-OFF signaling.
- Step 1.7: Task A remains 250 ms and 192 words; Task B remains one second and increased to 384 words for bounded formatting/UART work. Tick deltas use unsigned subtraction; heap and stack high-water values are reported in bytes.
- Hardware-independent diagnostic formatter and tick-wrap tests passed: 13 checks. Initial build and clean rebuild passed without compiler warnings. Clean PlatformIO report: RAM 17,308 / 131,072 bytes (13.2%); Flash 12,200 / 1,048,576 bytes (1.2%). ELF/BIN and ABI/handler details are in verification/evidence/phase1-step1.7-led-uart-build.txt.

- Step 1.8: the user reports that the diagnostic image was uploaded, the red/blue LEDs operated, USART1 output was captured over COM5, and a manual reset returned the board to the diagnostic startup. The raw capture is preserved at `verification/phase1-step1.8-hardware-serial.txt`; no original upload transcript or board-marking photo is present.
- Step 1.9: raw capture review found 368 records (220 consecutive records spanning 219 seconds), all with `rtDelta=1000`, `halDelta=1000`, `fault=0`, `heapFree=heapMin=13240B`, and `stackA=660B`; `stackB` was 1100B or 712B. The file-derived count differs from the supplied 320-record summary and is reported explicitly.
- Step 1.9 software verification: `python -m platformio run -e desksense_hw11` passed (RAM 17,308/131,072; flash 12,200/1,048,576); the documented GCC host test passed all 13 checks. ELF inspection confirmed ARM hard-float/VFPv4-D16 and expected startup/interrupt symbols.
- Step 1.9A: parsed the new continuity capture: 120 post-banner records from rtTick 1,000 to 120,000; no missing one-second records; RT/HAL deltas 1,000 ms; Task A/B increments +4/+1; all faults zero; heap stable at 13,240 bytes; stack high-water minima 660/712 bytes. The previous capture remains at `verification/phase1-step1.8-hardware-serial.txt`; the requested evidence-subfolder path for that older capture does not exist.

## Remaining evidence limits and later-phase work

- Exact physical board revision and MCU package marking remain unconfirmed; the startup banner reports the configured target only.
- The original firmware upload transcript remains unavailable. LED operation was observed by the user, but precise physical LED timing was not instrument-measured.
- Clock source/status and bus frequencies are runtime-reported configuration values; independent oscillator accuracy was not measured.
- The 30-minute integrated reliability requirement belongs to Phase 6 and is not a blocker to diagnostic-foundation closure.
- Broader sensor, Wi-Fi/MQTT, backend, dashboard, and assignment acceptance criteria remain pending. No application behavior is claimed.

## Phase 2 handoff (not started)

The first sensor milestone is to resolve U8 identity before selecting or implementing a driver. Preserve these facts: schematic U8 is labeled AHT21, the assignment requires AHT10, the listed 7-bit I2C address is `0x38`, and software I2C uses SCL `PE0` / SDA `PE1`. The shared address does not identify the exact sensor model. Confirm physical marking or other reliable model-specific evidence and protocol compatibility first. No driver was implemented in this review. Phase 2 requires separate authorization.
