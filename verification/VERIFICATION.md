# Verification matrix

**Status:** Hardware and end-to-end tests remain NOT TESTED. Phase 1 Steps 1.5-1.7 compile-only checks have separate software evidence below. No firmware upload or physical execution occurred.

| Test ID | Requirement IDs | Verification area / procedure | Expected result | Observed result | Evidence path | Pass/fail status |
|---|---|---|---|---|---|---|
| VER-01 | REQ-21–REQ-22 | AHT10 individual hardware test: acquire temperature and humidity; record units, setup, and repeatability. | Both valid measurements are demonstrated from the real sensor and documented; no fabricated samples. | Not run | None | NOT TESTED |
| VER-02 | REQ-21, REQ-23 | AP3216C individual hardware test: exercise light and proximity channels under controlled changes. | Both channels respond and are demonstrated with setup and limitations recorded. | Not run | None | NOT TESTED |
| VER-03 | REQ-21, REQ-24 | ICM20608 hardware test: stationary and controlled motion; capture acceleration, angular rate, and derived event. | Raw measurements are shown and the documented motion event distinguishes tested conditions repeatably. | Not run | None | NOT TESTED |
| VER-04 | REQ-20, REQ-26–REQ-27 | Inventory and fitted peripheral test for every component confirmed by board sources: buttons, LEDs/RGB, buzzer, LCD, matrix, IR receiver, Wi-Fi, RTC, Flash, microSD, and any additional module. | Each fitted/relevant item is identified, mapped from a verified source, and individually demonstrated or explicitly dispositioned with evidence. | Not run; fitted parts unverified | None | NOT TESTED |
| VER-05 | REQ-11-REQ-12, REQ-17, REQ-29-REQ-32 | Build and target test for STM32Cube HAL/LL, FreeRTOS portable layer, and absence of Arduino framework. | Reproducible non-Arduino build succeeds; FreeRTOS port starts correctly on hardware. | STM32Cube/FreeRTOS target build and ELF checks passed; no upload or runtime test | verification/evidence/phase1-step1.6-freertos-build.txt | PARTIAL / SOFTWARE-VERIFIED |
| VER-06 | REQ-33–REQ-35, REQ-65 | FreeRTOS concurrency and timing: observe sensing, communications, and control during normal and stressed operation. | Responsibilities progress concurrently within measured timing budgets without starvation or unsafe blocking. Budgets must be defined before test. | Not run | None | NOT TESTED |
| VER-07 | REQ-34–REQ-35, REQ-66 | Inter-task communication and consistency: exercise queues/state transfer under load. | Messages are not silently lost/corrupted; shared snapshots are coherent; overflow/error behavior is explicit. | Not run | None | NOT TESTED |
| VER-08 | REQ-13, REQ-42–REQ-47, REQ-67, REQ-80–REQ-82 | MQTT telemetry: connect device and broker; compare published messages with real sensor samples. | Bidirectional MQTT capability is demonstrated and telemetry corresponds to measured values/timestamps. | Not run | None | NOT TESTED |
| VER-09 | REQ-14, REQ-48–REQ-50 | InfluxDB persistence: publish device data, query after write, and restart/reconnect services. | Timestamped measurements persist and are queryable after the tested service recovery. | Not run | None | NOT TESTED |
| VER-10 | REQ-51–REQ-58 | Grafana visualization: compare current panels and historical queries to stored InfluxDB records. | Current and historical views reflect stored data and disclose stale/missing data. | Not run | None | NOT TESTED |
| VER-11 | REQ-60–REQ-61 | Valid remote commands: send each of at least two distinct commands. | Each authorized valid command reaches the intended output and receives an acknowledgment with actual output state. | Not run | None | NOT TESTED |
| VER-12 | REQ-40, REQ-68 | Invalid commands: malformed, unknown, and out-of-range requests. | Requests are rejected explicitly, do not produce unintended output changes, and return a clear result. | Not run | None | NOT TESTED |
| VER-13 | REQ-40, REQ-47 | Unauthorized commands: test requests lacking required authorization using an approved test identity. | Unauthorized requests are rejected and do not change output state; no credentials appear in evidence. | Not run | None | NOT TESTED |
| VER-14 | REQ-46, REQ-69 | Actual-state acknowledgment: compare response with independently observed output after success/failure. | Acknowledgment distinguishes request acceptance from application and reports the actual output state. | Not run | None | NOT TESTED |
| VER-15 | REQ-25, REQ-61 | Local control and arbitration: exercise local input, remote command, and simultaneous/conflicting events. | Documented priority is deterministic; results and actual states match policy in every tested case. | Not run; priority not selected | None | NOT TESTED |
| VER-16 | REQ-38–REQ-39, REQ-70 | Network disconnection and recovery: interrupt Wi-Fi/broker path, observe local operation, restore network. | Safe local behavior continues where designed; offline status is explicit; MQTT subscriptions/telemetry recover and data gaps are disclosed. | Not run | None | NOT TESTED |
| VER-17 | REQ-71 | Continuous operation: run integrated hardware continuously for at least 30 minutes with timestamps and health/output logging. | At least 30 continuous minutes are evidenced; resets, anomalies, and missing data are reported. | Not run | None | NOT TESTED |
| VER-18 | REQ-74–REQ-75 | Command-response latency: conduct at least 10 measured trials using a documented start/stop definition and timing source. | At least 10 valid measurements are retained; minimum, median, and maximum are calculated and reported with units. | Not run | None | NOT TESTED |
| VER-19 | REQ-76 | Actual hardware evidence review: inspect dated photos/logs/screenshots and associated procedure. | Evidence is from the real target/system, traceable to test IDs, and contains no simulated claims presented as hardware results. | Not run | None | NOT TESTED |
| VER-20 | REQ-16, REQ-77–REQ-79 | Clean-clone reproducibility: clone repository on a clean environment and follow documented setup without secret files. | Documented dependencies/configuration reproduce the authorized build/setup; no credentials are required from the repository. | Not run | None | NOT TESTED |
| VER-21 | D1, REQ-01, REQ-76 | Working-prototype evidence: demonstrate logging, monitoring, and controlling together on the actual board. | All three core capabilities operate end-to-end on the assigned board. | Not run | None | NOT TESTED |
| VER-22 | D2, REQ-16, REQ-77–REQ-79 | Repository deliverable: clean-clone review and credential/security scan. | Repository contains configuration, firmware path, ingestion service, instructions, evidence, and commit history without secrets/generated clutter. | Not run | None | NOT TESTED |
| VER-23 | D3, R1–R7 | Laboratory-report completeness review. | Report covers application, architecture, inventory, FreeRTOS, MQTT, InfluxDB, Grafana, control logic, methods, evidence, and limitations. | Not run; report pending | None | NOT TESTED |
| VER-24 | D4 | Photograph/screenshot evidence review. | Evidence shows the actual board/modules, build/upload, diagnostics, MQTT, database, Grafana, and acknowledged output change. | Not run | None | NOT TESTED |
| VER-25 | D5, REQ-62–REQ-75 | Submission verification-matrix review. | Matrix contains every required sensor/module/task/safety/reliability test, observed results, evidence links, limitations, and exclusions. | Partial documentation only | None | NOT TESTED |

## Evidence handling

- Preserve original evidence and associate each artifact with a test ID, date, hardware/firmware revision, setup, and operator.
- Record raw measurements before calculating summaries; state the latency clock, start/stop events, units, and median method.
- Keep software-only output distinct from physical hardware evidence.
- Store evidence only after it exists; never create placeholder images/logs that could be mistaken for results.
- Mark failed, skipped, inconclusive, and not-run tests explicitly; include limitations and recovery steps.

## Unresolved verification inputs

- Exact board revision, fitted modules, buses, pins, and safe states: blocked on official board sources and physical inspection.
- Timing budgets, command schema, authorization model, motion-event threshold, and local-control priority: design decisions pending review.

## Step 1.3 physical hardware verification checklist

| Check ID | Verification area | Test condition | Expected result | Observed result | Evidence path | Status |
|---|---|---|---|---|---|---|
| HW-01 | Actual board hardware revision | Inspect the fitted board markings and HW revision | Fitted revision and MCU identity match or are reconciled against HW1.1 | Not observed | None | NOT TESTED |
| HW-02 | MCU identification | Inspect MCU marking and debugger/system readout | STM32F407ZGT6 is physically identified | Not observed | None | NOT TESTED |
| HW-03 | Fitted environmental sensor model | Inspect U8 marking and communicate on PE0/PE1 | Physical model is AHT10 or documented AHT21-compatible/other device | Not observed | None | NOT TESTED |
| HW-04 | Fitted component inventory | Compare board with schematic HW1.1 page 4 and complete inventory | Fitted modules and exclusions are confirmed with board photos | Not observed | None | NOT TESTED |
| HW-05 | ST-LINK debugger detection | Connect board by USB with suitable programming interface; verify SWD communication with target MCU | ST-LINK V2.1/STM32F103CBT6 or exact alternatives are detected and SWD target communication succeeds | COM5 enumeration indicates ST-Link VCP; SWD target communication not tested | User-provided terminal output: COM5, 0483:374B | PARTIAL / NOT TESTED |
| HW-06 | Virtual serial port enumeration | Enumerate host serial ports after board/debugger connection | A documented virtual COM port is identified | Verified: COM5, STMicroelectronics STLink Virtual COM Port, VID:PID 0483:374B | User-provided PlatformIO `device list` terminal output | SOFTWARE-VERIFIED |
| HW-07 | Hardware pin mapping confirmation | Compare board-level measurements/source evidence with PIN_MAPPING.md | Confirmed pins match or discrepancies are recorded | Not observed | None | NOT TESTED |
| HW-08 | Software I2C environmental sensor | Probe PE0/PE1 and address 0x38 only if electrical setup is safe | Fitted device responds and model/data behavior is identified | Not observed | None | NOT TESTED |
| HW-09 | I2C2 AP3216C | Probe PF0/PF1 and address 0x1E | Device is fitted and communicates with repeatable light/proximity data | Not observed | None | NOT TESTED |
| HW-10 | I2C2 ICM20608-G | Probe PF0/PF1 and address 0x68 | Device is fitted and communicates with identifiable axes | Not observed | None | NOT TESTED |
| HW-11 | I2C2 ES8388/audio | Probe PF0/PF1 and address 0x10; identify fitted microphone/output | Codec fitting and a safe test path are confirmed | Not observed | None | NOT TESTED |
| HW-12 | Shared SPI2 operation | Test W25Q128 and RW007 separately with mutually exclusive CS | One device remains deselected during the other transaction; bus recovers | Not observed | None | NOT TESTED |
| HW-13 | RW007 identity | Inspect module and boot indicators/documentation | Firmware, boot-selection, and protocol are identified | Not observed | None | NOT TESTED |
| HW-14 | Active-low LEDs | Drive PF11/PF12 and observe onboard red/blue LEDs | OFF is inactive/high; ON is reliably visible; no green LED is assumed | Not observed | None | NOT TESTED |
| HW-15 | Active-low buttons | Exercise PC0/PC1/PC4/PC5 states and transitions | Stable press/release behavior and active-low polarity are observed | Not observed | None | NOT TESTED |
| HW-16 | LCD FSMC mapping | Verify ST7789V3 reset/backlight/control/data pins and read a known display pattern | Mapping, reset/backlight and at least one visual pattern agree with the schematic | Not observed | None | NOT TESTED |
| HW-17 | microSD SDIO | Card detect and SDIO read/write test | Card detect/clock/data/command behavior agrees with the documented mapping | Not observed | None | NOT TESTED |
| HW-18 | Expansion/auxiliary interface | Check CAN, RS485, USB, PMOD and expansion connector mappings against page 9/source evidence | Known fitted mappings and exclusions are recorded; unknown items remain UNVERIFIED | Not observed | None | NOT TESTED |
| HW-19 | Step 1.8 active-low LED diagnostics | Observe PF12 red and PF11 blue after separately authorized upload | Red toggles every 250 ms and blue every 1000 ms with verified active-low behavior; fatal indicator is red ON/blue OFF if safely exercised | Not observed | `verification/PHASE1_STEP1.8_HARDWARE_TEST.md` | NOT TESTED |
| HW-20 | Step 1.8 USART1 runtime diagnostics | Capture startup banner and at least 60 records from the documented VCP | 115200 8N1 data includes expected clock source/rates, task counters, elapsed ticks, heap, stack high-water bytes, and fault field | Not observed | `verification/PHASE1_STEP1.8_HARDWARE_TEST.md` | NOT TESTED |

| ENV-10 | Step 1.5 compile foundation | Run clean and normal PlatformIO builds without upload/flash/reset | Both builds succeed; ELF startup/clock/HAL symbols and memory usage are valid | Initial build and clean rebuild both succeeded | verification/evidence/phase1-step1.5-build.txt | SOFTWARE-VERIFIED |
| ENV-11 | Step 1.6 FreeRTOS bootstrap | Run normal and clean PlatformIO builds without upload/flash/reset; inspect ELF source/handler/ABI/memory evidence | Build succeeds without warnings; selected kernel/port, handlers, ABI, and memory are recorded; hardware execution remains separate | Initial and clean builds passed; SVC/PendSV/SysTick/TIM6 handlers, scheduler symbols, Cortex-M4F hard-float ABI, and memory sections verified from ELF | verification/evidence/phase1-step1.6-freertos-build.txt | SOFTWARE-VERIFIED (COMPILE ONLY) |
| ENV-12 | Step 1.7 LED/UART diagnostics | Run host formatter and tick-wrap checks, normal/clean PlatformIO builds, and inspect ELF symbols/sections without hardware access | Host checks and builds pass; pins, baud/configuration, memory, ABI, and handlers are documented; hardware execution stays separate | Host tests: 13 checks passed; initial and clean builds passed; RAM 17,308 / 131,072, Flash 12,200 / 1,048,576; hard-float ABI and expected handlers verified | `verification/evidence/phase1-step1.7-led-uart-build.txt` | SOFTWARE-VERIFIED (COMPILE ONLY) |

## Step 1.4 development environment verification

| Check ID | Verification area | Procedure/result | Observed result | Evidence path | Status |
|---|---|---|---|---|---|
| ENV-01 | Git tool | Read-only `git --version` and worktree inspection | Git 2.55.0.windows.5; repository currently on `main` | Development environment command output | SOFTWARE-VERIFIED |
| ENV-02 | Python and PlatformIO | Run Python and PlatformIO version/system checks | Python 3.14.0; PlatformIO Core 6.2.0; standalone executable unavailable on PATH | Development environment command output | SOFTWARE-VERIFIED |
| ENV-03 | VS Code | Read VS Code version metadata | VS Code 1.150.0, commit c1c08d4bc39acf595a956a93846b9cd257d466af | Development environment command output | SOFTWARE-VERIFIED |
| ENV-04 | Installed ST platform | Read global PlatformIO package inventory | ststm32 20.0.0, STM32CubeF4 1.28.3, GNU ARM 1.70201.0, OpenOCD 3.1200.7 | Development environment command output | SOFTWARE-VERIFIED |
| ENV-05 | RT-Spark board manifest | Search local PlatformIO boards and manifests | No RT-Spark/Spark-1 manifest found | `python -m platformio boards stm32f407` and local board directory | NOT TESTED AS TARGET-COMPATIBLE |
| ENV-06 | STM32CubeF407 support | Inspect CMSIS, startup, HAL, RCC, GPIO, UART, I2C, SPI, SD, and linker assets | Required device/startup/HAL/linker assets are locally present; project-owned 8 MHz HSE override and HAL configuration are active | Local package paths | SOFTWARE-VERIFIED |
| ENV-07 | FreeRTOS availability and integration | Inspect bundled middleware/port and build the project-selected configuration | Kernel and correct port are selected, version/license recorded, and project build succeeds | Bundled V10.3.1 GCC ARM_CM4F sources compile in desksense_hw11; runtime remains unverified | documentation/FREERTOS_DESIGN.md | SOFTWARE-VERIFIED (COMPILE ONLY) |
| ENV-08 | ST-LINK detection | Run Windows PnP and PlatformIO device-list inspection | COM5 VCP is verified; SWD target communication remains pending | COM5 ST-Link Virtual COM Port, VID:PID 0483:374B | User-provided `python -m platformio device list` output | SOFTWARE-VERIFIED VCP / SWD NOT TESTED |
| ENV-09 | Serial-port detection | Run PlatformIO and OS/pySerial port enumeration | COM5 is available; port ownership/execution remain pending | COM5, 0483:374B, STMicroelectronics STLink Virtual COM Port | User-provided `python -m platformio device list` output | SOFTWARE-VERIFIED |
