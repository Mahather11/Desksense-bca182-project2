# Project progress

**Current milestone:** Phase 1, Step 1.7 - compile-only LED and UART diagnostics.
**Overall status:** The STM32Cube foundation, FreeRTOS diagnostic tasks, active-low LED module, USART1 diagnostics, and hardware-independent formatter tests compile/pass. No firmware has been uploaded or physically executed.
**Scope boundary:** Step 1.7 software is complete. Stop before Step 1.8 hardware execution; no upload, flash, erase, reset, debugger probe, or serial device access occurred.

## Phase checklist

- [x] **Phase 0 — Repository creation:** Existing Git repository, branch, remote, starter files, and clean baseline confirmed.
- [ ] **Phase 1 - System design and environment setup:** Steps 1.2B-1.7 software/documentation work completed; Step 1.8 physical board validation and the broader Phase 1 gate remain pending.
- [ ] **Phase 2 — Onboard hardware integration:** Not started; no firmware or hardware integration.
- [ ] **Phase 3 — Wi-Fi and MQTT communication:** Not started.
- [ ] **Phase 4 — Backend and InfluxDB logging:** Not started.
- [ ] **Phase 5 — Grafana monitoring and control interface:** Not started.
- [ ] **Phase 6 — System testing and reliability:** Not started; all verification is NOT TESTED.
- [ ] **Phase 7 — Documentation and final submission:** Not started; D1–D5 and final report remain pending implementation evidence.

## Completed in current step

- Inspected current Git branch, status, remote, tracked files, README, and license.
- Confirmed Git 2.55.0.windows.5 and Python 3.14.0 are available.
- Confirmed VS Code 1.150.0 and PlatformIO Core 6.2.0 (`python -m platformio`); standalone `pio`/`platformio` commands are not on PATH.
- Read-only PlatformIO global inventory reports three development platforms, including `ststm32` 20.0.0, STM32CubeF4 framework 1.28.3, and ARM GCC toolchain 1.70201.0. No project target compatibility has been verified.
- Serial-port enumeration via pySerial reported no available ports; no board connection is confirmed.
- Reconciled the architect-reviewed summary of all eight assignment pages, including requirements, conditional items, the 100-point rubric, and D1–D5.
- Created the project documentation baseline and reconciled the R1–R7 rubric and D1–D5 deliverables.
- Reconciled HW1.1 schematic page 1–10 data: MCU, clocks, debug, software I2C, I2C2, SPI2, I/O, LCD, audio, storage, expansion, and ST-LINK.
- Created [PIN_MAPPING.md](PIN_MAPPING.md) and expanded the schematic-based hardware inventory.
- Recorded open AHT10/AHT21 and RW007 firmware/protocol uncertainties.
- Recorded Git, Python, PlatformIO, VS Code, ST platform, STM32CubeF4, GNU ARM, OpenOCD, and board-manifest audit results.
- Confirmed no exact RT-Spark board manifest is locally installed.
- Initially no ST-LINK or COM port was detected; the later user-provided `python -m platformio device list` result verified COM5: `0483:374B`, STMicroelectronics STLink Virtual COM Port.
- Created custom board manifest `desksense_rtspark_hw11.json`, `platformio.ini`, project HAL configuration, 168 MHz clock module, and minimal `main.c`.
- Initial build validation and clean rebuild both succeeded; Flash 3168 bytes / RAM 44 bytes by PlatformIO report.
- Step 1.5 baseline evidence recorded startup, clock, and HAL symbols before FreeRTOS integration.
- Step 1.6: configured bundled FreeRTOS 10.3.1 GCC ARM_CM4F with heap_4, two fixed-period diagnostic tasks, malloc/stack/assert failure hooks, and a TIM6 HAL timebase separate from FreeRTOS SysTick.
- Step 1.6 clean rebuild passed: PlatformIO RAM 16,788 / 131,072 bytes (12.8%); Flash 7,156 / 1,048,576 bytes (0.7%); no compiler warnings.
- ELF inspection confirmed SVC, PendSV, SysTick, TIM6_DAC handlers, scheduler/task creation symbols, and Cortex-M4F hard-float ABI. No hardware runtime is claimed.
- Step 1.7: added modular active-low PF12/PF11 LED control with inactive-high preload, USART1 PA9/PA10 AF7 at 115200 8N1/no flow control, bounded polling transmit, a boot clock/version banner, periodic runtime telemetry, and fail-safe red-ON/blue-OFF signaling.
- Step 1.7: Task A remains 250 ms and 192 words; Task B remains one second and increased to 384 words for bounded formatting/UART work. Tick deltas use unsigned subtraction; heap and stack high-water values are reported in bytes.
- Hardware-independent diagnostic formatter and tick-wrap tests passed: 13 checks. Initial build and clean rebuild passed without compiler warnings. Clean PlatformIO report: RAM 17,308 / 131,072 bytes (13.2%); Flash 12,200 / 1,048,576 bytes (1.2%). ELF/BIN and ABI/handler details are in verification/evidence/phase1-step1.7-led-uart-build.txt.
- The manual hardware procedure is verification/PHASE1_STEP1.8_HARDWARE_TEST.md. COM5 enumeration alone does not demonstrate UART output or SWD/target execution; all physical checks remain NOT TESTED.

## Pending tasks

- No assignment or schematic PDF-dependent reconciliation remains; both PDFs are intentionally outside the repository.
- Review the Step 1.7 build evidence and Step 1.8 hardware procedure; separately authorize any physical board validation.
- Obtain official board documentation for the exact Spark-1 revision and verify the fitted-hardware inventory and interfaces.
- Resolve the AHT10/AHT21 and RW007 firmware/protocol uncertainties.
- Continue later implementation phases only when explicitly authorized and maintain evidence-backed status.

## Blockers and risks

1. **Board sources missing:** Hardware completeness, exact fitted parts, interfaces, and all pin mappings are unverified.
2. **Physical target behavior unverified:** The STM32F407ZGT6 custom target configuration compiles, but board compatibility at runtime, clock startup, and scheduler operation remain untested.
3. **No physical verification:** No board was inspected, flashed, or tested; no sensor readings or evidence exist.
4. **AHT10/AHT21 discrepancy:** U8 is labeled AHT21; assignment requires AHT10; physical identification is pending.
5. **RW007 uncertainty:** Firmware version, boot-selection sequence, and transport protocol are unknown.
6. **Custom target manifest:** The project-owned HW1.1 manifest compiles, but physical board revision and peripheral compatibility still require confirmation.
7. **Hardware detection:** COM5 is verified for Virtual COM enumeration, but SWD target communication is pending.
8. **Physical execution:** No upload, reset, or firmware execution evidence exists.

## Next authorized action

Human reviewer: review verification/evidence/phase1-step1.7-led-uart-build.txt, documentation/FREERTOS_DESIGN.md, and verification/PHASE1_STEP1.8_HARDWARE_TEST.md. No board upload, reset, debug probe, or flash occurred. Stop before Step 1.8 hardware execution until it is separately authorized.
## Step 1.6 - FreeRTOS compile-only bootstrap

Implemented and software-verified:

- Project-owned FreeRTOSConfig.h, version-checked source resolver, and five bundled FreeRTOS kernel/port sources.
- GCC ARM_CM4F port with heap_4, 16 KiB configured FreeRTOS heap, dynamic allocation, stack-overflow checking, and allocation-failure handling.
- Separate HAL TIM6 1 ms timebase and FreeRTOS SysTick; TIM6 is reserved for HAL tick.
- Two diagnostic tasks using 250 ms and 1000 ms vTaskDelayUntil() periods, priority 1, and 192-word stacks.
- Debugger-visible fail-stop codes for initialization, clock/timebase, task/scheduler, allocation, stack, and assertion failures.
- Initial and clean builds passed. Full memory and ELF details are recorded in verification/evidence/phase1-step1.6-freertos-build.txt.

Not verified: board clock startup, actual scheduler/task execution, stack high-water marks, free runtime heap, interrupt behavior on the target, or any sensor/peripheral operation. No hardware operation was performed. Final clean build completed in 5.08 seconds; git diff --check passed.

## Step 1.7 - LED and UART diagnostic integration

Implemented and software-verified:

- Added `board_led` and `diagnostic_uart` modules. PF12 red and PF11 blue are the only LED GPIOs configured; both active-low outputs are preloaded inactive/high before output mode.
- Added USART1 diagnostic output on PA9/PA10 AF7 at 115200 baud, 8 data bits, no parity, one stop bit, no flow control. The UART uses bounded polling with a maximum 384-byte message and 50 ms HAL timeout.
- Added a startup banner identifying the project/step, MCU, STM32CubeF4/HAL/FreeRTOS versions, configured and active clock source/status, SYSCLK/HCLK/APB clocks, HAL TIM6 timebase, and FreeRTOS tick rate.
- Task A toggles red every 250 ms and counts iterations. Task B toggles blue every 1000 ms, reports task counters, wrap-safe RTOS/HAL tick deltas, FreeRTOS current/minimum heap, both task stack high-water marks converted to bytes, and fault code.
- Task B stack is 384 words (1,536 bytes), up from 192 words, to accommodate status formatting and UART calls. FreeRTOS heap remains configured at 16 KiB; actual runtime margin is unmeasured.
- Added hardware-independent status-formatting and wrap-safe tick-delta tests: 13 checks passed. Initial and clean PlatformIO builds passed. The clean-build PIO report is RAM 17,308 / 131,072 bytes and Flash 12,200 / 1,048,576 bytes.
- ELF inspection confirmed hard-float Cortex-M4 ABI, expected RTOS/HAL handlers and UART symbols, and no Arduino setup/loop symbols. Details are in the Step 1.7 evidence file.

Not verified: physical board revision, SWD connection, clock startup, FreeRTOS task execution, LED polarity/visibility, USART1 routing/output, UART timeout behavior, runtime heap, and stack margins. The Step 1.8 procedure is documentation only; it has not been run.
