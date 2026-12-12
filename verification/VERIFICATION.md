# Verification matrix

**Step 2.2C status** — PASS for isolated environmental measurement, preliminary responsiveness, manual reset recovery and two-minute continuity. All 132 host checks and all three firmware builds passed during this review. [Final report](PHASE2_STEP2.2_FINAL_REPORT.md)

**Status:** Phase 1 diagnostic foundation PASS; Phase 2 Step 2.1C PASS for defined software/address-probe scope: recovered upload transcript verifies ST-LINK programming/verification, and serial capture reports I2C_INIT=OK, I2C_IDLE=OK, and one 0x38 ACK. U8 part identification and electrical bus characterization remain open. The Step 1.9A evidence includes: the user-provided continuity capture has a startup banner followed by 120 consecutive one-second records through the 120-second runtime mark, and the target build plus 13 host checks pass. Broader assignment hardware/end-to-end criteria remain open or NOT TESTED. No hardware action was performed during this review.

| Test ID | Requirement IDs | Verification area / procedure | Expected result | Observed result | Evidence path | Pass/fail status |
|---|---|---|---|---|---|---|
| VER-01 | REQ-21–REQ-22 | AHT10 individual hardware test: acquire temperature and humidity; record units, setup, and repeatability. | Both valid measurements are demonstrated from the real sensor and documented; no fabricated samples. | Temperature and humidity acquired on the fitted board, including 62 consecutive valid readings in the continuous run. Exact AHT10/AHT21 identity unresolved | [Step 2.2C](PHASE2_STEP2.2_FINAL_REPORT.md) | PASS for acquisition / PARTIAL for named-part verification |
| VER-02 | REQ-21, REQ-23 | AP3216C individual hardware test: exercise light and proximity channels under controlled changes. | Both channels respond and are demonstrated with setup and limitations recorded. | Not run | None | NOT TESTED |
| VER-03 | REQ-21, REQ-24 | ICM20608 hardware test: stationary and controlled motion; capture acceleration, angular rate, and derived event. | Raw measurements are shown and the documented motion event distinguishes tested conditions repeatably. | Not run | None | NOT TESTED |
| VER-04 | REQ-20, REQ-26–REQ-27 | Inventory and fitted peripheral test for every component confirmed by board sources: buttons, LEDs/RGB, buzzer, LCD, matrix, IR receiver, Wi-Fi, RTC, Flash, microSD, and any additional module. | Each fitted/relevant item is identified, mapped from a verified source, and individually demonstrated or explicitly dispositioned with evidence. | Not run; fitted parts unverified | None | NOT TESTED |
| VER-05 | REQ-11-REQ-12, REQ-17, REQ-29-REQ-32 | Build and target test for STM32Cube HAL/LL, FreeRTOS portable layer, and absence of Arduino framework. | Reproducible non-Arduino build succeeds; FreeRTOS port starts correctly on hardware. | STM32Cube/FreeRTOS build and ELF checks pass; limited Step 1.8 diagnostic runtime evidence is in HW-20; no broader system runtime test | verification/evidence/phase1-step1.6-freertos-build.txt | PARTIAL / SOFTWARE-VERIFIED |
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
| VER-19 | REQ-76 | Actual hardware evidence review: inspect dated photos/logs/screenshots and associated procedure. | Evidence is from the real target/system, traceable to test IDs, and contains no simulated claims presented as hardware results. | Phase 1 original upload transcript and LED timing remain unavailable; Step 2.1 recovered upload transcript and probe capture are present. Board-photo review remains architect-reported; images are not stored. | `verification/PHASE1_FINAL_REPORT.md`; `verification/PHASE2_STEP2.1_FINAL_REPORT.md` | PARTIAL (overall-system evidence) |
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

- PCB revision HW: V1.1 is reported from architect-reviewed user photographs; exact MCU/U8 markings, bus waveform, pull-up values, sensor readings, and safe states remain unverified.
- Timing budgets, command schema, authorization model, motion-event threshold, and local-control priority: design decisions pending review.

## Step 1.3 physical hardware verification checklist

| Check ID | Verification area | Test condition | Expected result | Observed result | Evidence path | Status |
|---|---|---|---|---|---|---|
| HW-01 | Actual board hardware revision | Inspect the fitted board markings and HW revision | Fitted revision and MCU identity match or are reconciled against HW1.1 | Architect reports user photographs show RT-Spark Spark-1 PCB marking HW: V1.1; MCU marking unreadable. Agent did not inspect photos. | User-provided photos, not stored | PARTIAL / USER-ARCHITECT-REPORTED |
| HW-02 | MCU identification | Inspect MCU marking and debugger/system readout | STM32F407ZGT6 is physically identified | Not observed | None | NOT TESTED |
| HW-03 | Fitted environmental sensor model | Inspect U8 marking and communicate on PE0/PE1 | Physical model is AHT10 or documented AHT21-compatible/other device | U8 marking unreadable. Ready-state measurements succeeded over PE0/PE1 at 0x38. | [Step 2.2C](PHASE2_STEP2.2_FINAL_REPORT.md) | IDENTITY UNCONFIRMED |
| HW-04 | Fitted component inventory | Compare board with schematic HW1.1 page 4 and complete inventory | Fitted modules and exclusions are confirmed with board photos | Not observed | None | NOT TESTED |
| HW-05 | ST-LINK debugger detection | Connect board by USB with suitable programming interface; verify SWD communication with target MCU | ST-LINK V2.1/STM32F103CBT6 or exact alternatives are detected and SWD target communication succeeds | Recovered original terminal transcript records `upload_protocol = stlink`, programming finished, `Verified OK`, target reset, and SUCCESS. | `verification/evidence/phase2-step2.1-upload.txt` | PASS (RECOVERED USER TRANSCRIPT) |
| HW-06 | Virtual serial port enumeration | Enumerate host serial ports after board/debugger connection | A documented virtual COM port is identified | Verified: COM5, STMicroelectronics STLink Virtual COM Port, VID:PID 0483:374B | User-provided PlatformIO `device list` terminal output | SOFTWARE-VERIFIED |
| HW-07 | Hardware pin mapping confirmation | Compare board-level measurements/source evidence with PIN_MAPPING.md | Confirmed pins match or discrepancies are recorded | Not observed | None | NOT TESTED |
| HW-08 | Software I2C address probe | Run the one-shot 0x38 probe on configured PE0/PE1 | Address responds; sensor model/data behavior requires separate evidence | Serial reports `I2C_INIT=OK`, `I2C_IDLE=OK`, and one `0x38 ACK model=UNIDENTIFIED`. | `verification/evidence/phase2-step2.1-hardware-probe.txt` | LIMITED PASS (ADDRESS ONLY) |
| HW-09 | I2C2 AP3216C | Probe PF0/PF1 and address 0x1E | Device is fitted and communicates with repeatable light/proximity data | Step 2.3C ACK and Step 2.4C operator-confirmed ALS/PS response with valid ALS/PS/IR records. Exact identity, accuracy and PG13 remain open. | [Step 2.4C](PHASE2_STEP2.4_FINAL_REPORT.md) | PASS for isolated acquisition and response |
| HW-10 | I2C2 ICM20608-G | Probe PF0/PF1 and address 0x68 | Device is fitted and communicates with identifiable axes | 0x68 ACK on first attempt. Device identity and functional test pending. | [Step 2.3C](PHASE2_STEP2.3_FINAL_REPORT.md) | PASS for address only |
| HW-11 | I2C2 ES8388/audio | Probe PF0/PF1 and address 0x10; identify fitted microphone/output | Codec fitting and a safe test path are confirmed | 0x10 ACK on first attempt. Device identity and functional test pending. | [Step 2.3C](PHASE2_STEP2.3_FINAL_REPORT.md) | PASS for address only |
| HW-12 | Shared SPI2 operation | Test W25Q128 and RW007 separately with mutually exclusive CS | One device remains deselected during the other transaction; bus recovers | Not observed | None | NOT TESTED |
| HW-13 | RW007 identity | Inspect module and boot indicators/documentation | Firmware, boot-selection, and protocol are identified | Not observed | None | NOT TESTED |
| HW-14 | Active-low LEDs | Drive PF11/PF12 and observe onboard red/blue LEDs | OFF is inactive/high; ON is reliably visible; no green LED is assumed | Not observed | None | NOT TESTED |
| HW-15 | Active-low buttons | Exercise PC0/PC1/PC4/PC5 states and transitions | Stable press/release behavior and active-low polarity are observed | Not observed | None | NOT TESTED |
| HW-16 | LCD FSMC mapping | Verify ST7789V3 reset/backlight/control/data pins and read a known display pattern | Mapping, reset/backlight and at least one visual pattern agree with the schematic | Not observed | None | NOT TESTED |
| HW-17 | microSD SDIO | Card detect and SDIO read/write test | Card detect/clock/data/command behavior agrees with the documented mapping | Not observed | None | NOT TESTED |
| HW-18 | Expansion/auxiliary interface | Check CAN, RS485, USB, PMOD and expansion connector mappings against page 9/source evidence | Known fitted mappings and exclusions are recorded; unknown items remain UNVERIFIED | Not observed | None | NOT TESTED |
| HW-19 | Step 1.8 active-low LED diagnostics | Observe red PF12 and blue PF11; measure the configured 250 ms / 1000 ms toggle periods. | Both LEDs show correct polarity and timing; fatal indication only if safely tested. | User reports red/blue diagnostic operation. Exact cadence was not instrumented, and no fatal-state test was reported. | `verification/PHASE1_FINAL_REPORT.md` (user-reported evidence) | PARTIAL / USER-REPORTED |
| HW-20 | Step 1.8 USART1 runtime diagnostics | Capture startup banner and at least 60 consecutive one-second records from the VCP. | 115200 8N1 output contains expected clock/status, task counters, tick deltas, heap, stack high-water bytes, and fault. | New continuity capture has one startup banner followed by 120 consecutive records (rtTick 1,000-120,000); RT/HAL intervals are 1,000 ms, task increments +4/+1, heap is stable at 13,240 bytes, stack high-water values are 660/712-1,100 bytes, and all fault codes are zero. User-reported COM5 VCP; LED visibility is user-reported and cadence was not measured. | `verification/evidence/phase1-step1.8-boot-continuity.txt` | PASS (USER-PROVIDED CAPTURE; diagnostic scope) |

| ENV-10 | Step 1.5 compile foundation | Run clean and normal PlatformIO builds without upload/flash/reset | Both builds succeed; ELF startup/clock/HAL symbols and memory usage are valid | Initial build and clean rebuild both succeeded | verification/evidence/phase1-step1.5-build.txt | SOFTWARE-VERIFIED |
| ENV-11 | Step 1.6 FreeRTOS bootstrap | Run normal and clean PlatformIO builds without upload/flash/reset; inspect ELF source/handler/ABI/memory evidence | Build succeeds without warnings; selected kernel/port, handlers, ABI, and memory are recorded; hardware execution remains separate | Initial and clean builds passed; SVC/PendSV/SysTick/TIM6 handlers, scheduler symbols, Cortex-M4F hard-float ABI, and memory sections verified from ELF | verification/evidence/phase1-step1.6-freertos-build.txt | SOFTWARE-VERIFIED (COMPILE ONLY) |
| ENV-12 | Step 1.7 LED/UART diagnostics | Run host formatter and tick-wrap checks, normal/clean PlatformIO builds, and inspect ELF symbols/sections without hardware access | Host checks and builds pass; pins, baud/configuration, memory, ABI, and handlers are documented; hardware execution stays separate | Host tests: 13 checks passed; initial and clean builds passed; RAM 17,308 / 131,072, Flash 12,200 / 1,048,576; hard-float ABI and expected handlers verified | `verification/evidence/phase1-step1.7-led-uart-build.txt` | SOFTWARE-VERIFIED (COMPILE ONLY) |
| ENV-13 | Step 1.9 reproducible software verification | Re-run the target build and documented host test; inspect the current ELF ABI and expected startup/handler symbols. | Build, tests, ABI, and handlers are reproducible without device access. | Build passed (RAM 17,308/131,072; Flash 12,200/1,048,576); 13 host checks passed; hard-float VFPv4-D16 ELF and expected startup/handlers confirmed. | `verification/PHASE1_FINAL_REPORT.md` | SOFTWARE-VERIFIED |
| ENV-14 | Step 1.9A continuity and documentation validation | Parse new capture; reproduce target build and documented host checks; run `git diff --check`; confirm no firmware/configuration/test sources changed. | Startup-to-120-second continuity and software validation pass; documentation-only change. | Capture parser found 120 post-banner records, zero missing intervals, and passing timing/counter/fault/heap/stack checks. Build and 13 host checks passed; `git diff --check` passed; no firmware/configuration/test sources changed. | `verification/PHASE1_FINAL_REPORT.md` | SOFTWARE-VERIFIED; USER-PROVIDED HARDWARE EVIDENCE |

## Step 1.4 development environment verification

| Check ID | Verification area | Procedure/result | Observed result | Evidence path | Status |
|---|---|---|---|---|---|
| ENV-01 | Git tool | Read-only `git --version` and worktree inspection | Git 2.55.0.windows.5; repository currently on `main` | Development environment command output | SOFTWARE-VERIFIED |
| ENV-02 | Python and PlatformIO | Run Python and PlatformIO version/system checks | Python 3.14.0; PlatformIO Core 6.2.0; standalone executable unavailable on PATH | Development environment command output | SOFTWARE-VERIFIED |
| ENV-03 | VS Code | Read VS Code version metadata | VS Code 1.150.0, commit c1c08d4bc39acf595a956a93846b9cd257d466af | Development environment command output | SOFTWARE-VERIFIED |
| ENV-04 | Installed ST platform | Read global PlatformIO package inventory | ststm32 20.0.0, STM32CubeF4 1.28.3, GNU ARM 1.70201.0, OpenOCD 3.1200.7 | Development environment command output | SOFTWARE-VERIFIED |
| ENV-05 | RT-Spark board manifest | Search local PlatformIO boards and manifests | No RT-Spark/Spark-1 manifest found | `python -m platformio boards stm32f407` and local board directory | NOT TESTED AS TARGET-COMPATIBLE |
| ENV-06 | STM32CubeF407 support | Inspect CMSIS, startup, HAL, RCC, GPIO, UART, I2C, SPI, SD, and linker assets | Required device/startup/HAL/linker assets are locally present; project-owned 8 MHz HSE override and HAL configuration are active | Local package paths | SOFTWARE-VERIFIED |
| ENV-07 | FreeRTOS availability and integration | Inspect bundled middleware/port and build the project-selected configuration | Kernel and correct port are selected, version/license recorded, and project build succeeds | Bundled V10.3.1 GCC ARM_CM4F sources compile; limited diagnostic runtime is supported by Step 1.8 capture; application-task behavior is unverified. | `documentation/FREERTOS_DESIGN.md` | SOFTWARE-VERIFIED + LIMITED DIAGNOSTIC RUNTIME |
| ENV-08 | ST-LINK detection | Run Windows PnP and PlatformIO device-list inspection | COM5 VCP is verified; SWD target communication is separately evidenced | Phase 1 original transcript remains unavailable; recovered Step 2.1 upload transcript records successful ST-LINK programming/verification. No fresh device enumeration was performed in this review. | `verification/evidence/phase2-step2.1-upload.txt`; `verification/PHASE1_FINAL_REPORT.md` | STEP 2.1 PASS; PHASE 1 ORIGINAL TRANSCRIPT UNAVAILABLE |
| ENV-09 | Serial-port detection | Run PlatformIO and OS/pySerial port enumeration | COM5 is available; port ownership/execution remain pending | COM5, 0483:374B, STMicroelectronics STLink Virtual COM Port | User-provided `python -m platformio device list` output | SOFTWARE-VERIFIED |

## Step 1.9A final-review summary

The new continuity capture is analyzed separately from the earlier capture. It contains one startup banner and 120 consecutive post-banner records from `rtTick=1000` to `120000`, with no missing one-second intervals. The final record is at 120 seconds after startup; 119 seconds elapse between the first and last samples. The previous capture remains preserved at `verification/phase1-step1.8-hardware-serial.txt`; the requested copy at `verification/evidence/phase1-step1.8-hardware-serial.txt` is missing. The old capture's 368-record count is not reused as the new test result.

The defined diagnostic-foundation criteria pass. LED operation is user-reported; physical cadence was not instrument-measured. Board/MCU markings and the Phase 1 original upload transcript remain unavailable. Clock values are firmware-reported; frequency accuracy was not independently measured. Full-system 30-minute reliability belongs to Phase 6 and remains NOT TESTED, not a blocker to this diagnostic-scope closure. Broader assignment requirements remain tracked in `documentation/PROJECT_REQUIREMENTS.md`.


## Phase 2 Step 2.1 software verification

| Check | Procedure | Result | Status |
|---|---|---|---|
| Native I2C protocol tests | gcc -std=c11 -Wall -Wextra -Werror -pedantic -I include src/soft_i2c.c tests/soft_i2c_test.c; execute the produced test | 48 mock checks cover address conversion, ACK/NACK, START/STOP, repeated START, byte order, timeout, wraparound, busy/stuck bus and bounded recovery. Mock only. | SOFTWARE-VERIFIED |
| Existing diagnostic host checks | Follow the Phase 1 documented GCC command | 13 checks passed after additions. | SOFTWARE-VERIFIED |
| Default firmware build | python -m platformio run -e desksense_hw11 and a clean rebuild | Passed; unchanged PlatformIO memory report: RAM 17,308/131,072 bytes; Flash 12,200/1,048,576 bytes. | SOFTWARE-VERIFIED |
| Isolated probe build/upload | python -m platformio run -e desksense_step2_probe; inspect recovered upload transcript | Build and ST-LINK upload verification succeeded; no new upload performed during this review. | SOFTWARE + USER-RECOVERED HARDWARE EVIDENCE |
| Address-level probe response | Inspect the saved probe capture for initialization, idle check, and address ACK | I2C_INIT=OK; I2C_IDLE=OK; one 0x38 ACK. Exact U8 model/readings remain unverified. | LIMITED HARDWARE PASS |

## Phase 2 Step 2.1C evidence review

| Check | Evidence and result | Status |
|---|---|---|
| PCB revision | Architect reports user photographs show RT-Spark Spark-1, PCB `HW: V1.1`; MCU marking unreadable. Images are not in repository and were not inspected by this agent. | USER/ARCHITECT-REPORTED |
| Probe-image upload | Recovered original transcript records ST-LINK programming, `Verified OK`, target reset, and SUCCESS. | PASS (RECOVERED ORIGINAL OUTPUT) |
| Probe execution | Saved serial capture shows configured PLL/SYSCLK/HCLK, `I2C_INIT=OK`, `I2C_IDLE=OK`, and one 0x38 ACK. | LIMITED HARDWARE PASS |
| Sensor identity/readings | U8 marking unreadable; no model-specific command or temperature/humidity reading. | NOT TESTED |
| Electrical/timing behavior | No independent pin continuity, pull-up, waveform, frequency, stretch, or hardware-recovery measurements. | NOT TESTED |

The Step 2.1C acceptance package is **PASS for its defined software and physical address-probe scope**: the recovered upload transcript and serial probe capture are present and consistent. Sensor identity, sensor readings, and electrical/timing characterization remain NOT TESTED and are not implied by this closure.

## Phase 2 Step 2.2 verification

| Check ID | Procedure | Result | Status |
|---|---|---|---|
| VER-26 | Strict host compile and run of AHT driver/adapter tests, software-I2C mocks, and existing diagnostic tests | AHT suite 71/71; software-I2C suite 48/48; diagnostic suite 13/13. Total 132 checks, zero failures. | PASS — SOFTWARE |
| VER-27 | Clean PlatformIO build of desksense_hw11, desksense_step2_probe, and desksense_step2_env | All passed for STM32F407ZGT6. RAM/Flash: 17,308/12,200 B; 636/11,324 B; 764/12,824 B respectively. Candidate delta from probe: +128 B RAM, +1,500 B Flash. | PASS — SOFTWARE |
| VER-28 | Physical candidate measurement, reset recovery and preliminary continuous run | Bus initialized and idle, reported calibrated-ready without initialization write. Response 53/53 valid. Continuity 62/62 over 121.896 s, zero errors or missing records. Exact U8 identity and electrical characterization remain open. | PASS for defined Step 2.2C scope |

| Check ID | Procedure | Result | Status |
|---|---|---|---|
| ENV-15 | Build the isolated AHT candidate target after cleaning its output directory | desksense_step2_env builds cleanly with the same STM32Cube/FreeRTOS platform manifest; reported use 764/131,072 B RAM and 12,824/1,048,576 B Flash. Scheduler is not started by this diagnostic. | SOFTWARE-VERIFIED |

[Build and host-test evidence](evidence/phase2-step2.2-environmental-driver-build.txt) and [hardware results with capture hashes](PHASE2_STEP2.2_FINAL_REPORT.md) support Step 2.2 closure. VER-17 remains open for the later 30-minute integrated test.

## Phase 2 Step 2.3 verification

| ID | Check | Result |
|---|---|---|
| VER-29 | Reproduce baseline before changes and rerun all host suites | PASS. Three baseline builds and 132 existing checks passed. Final host run passed 200 checks including 68 mock HAL checks. Step 2.3C reproduced the 200 checks. |
| VER-30 | Build all four firmware profiles and inspect target ABI and HAL timebase | PASS. Initial and clean builds passed. All four ELF files use hard-float and retain the TIM6 handler. Step 2.3C reproduced all four builds and memory figures. |
| VER-31 | Verify physical I2C2 idle and independent address responses at 0x1E, 0x68 and 0x10 | PASS. Operator capture shows I2C2 init and idle success after reported manual reset. All three addresses ACKed on the first attempt. Zero failures and skips. Historical ST-LINK upload transcript unavailable. |

[Actual build and host evidence](evidence/phase2-step2.3-hardware-i2c2-build.txt) · [Step 2.3C final report and capture hashes](PHASE2_STEP2.3_FINAL_REPORT.md). HW-09 through HW-11 retain their separate peripheral verification criteria.

## Phase 2 Step 2.4A software verification

| ID | Check | Observed result |
|---|---|---|
| VER-32 | Baseline and full GCC host regression | PASS. Existing suites 200/200 before changes. Final suites 567/567 including 367 AP3216C mock checks. Step 2.4C reproduced 567/567. |
| VER-33 | Initial and clean builds and ABI inspection | PASS. All five profiles passed. The new profile uses 924 B SRAM and 14,872 B flash. Hard-float Cortex-M4F and TIM6 confirmed. Step 2.4C reproduced all five builds and memory figures. |
| VER-34 | Physical AP3216C ALS, PS and IR measurement and recovery | PASS. Historical ST-LINK verify, complete startup, operator-confirmed stimuli and reset, 64 valid response records and 130 valid post-reset records spanning 129.129 seconds. Standalone light log unavailable. [Step 2.4C](PHASE2_STEP2.4_FINAL_REPORT.md) |

[Build and host-test evidence](evidence/phase2-step2.4-ap3216c-build.txt) · [Manual hardware procedure](PHASE2_STEP2.4_HARDWARE_TEST.md)
