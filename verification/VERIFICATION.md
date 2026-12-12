# Verification matrix

**Step 2.2C status** — PASS for isolated environmental measurement, preliminary responsiveness, manual reset recovery and two-minute continuity. All 132 host checks and all three firmware builds passed during this review. [Final report](PHASE2_STEP2.2_FINAL_REPORT.md)

**Step 2.5C status** — CLOSED for the isolated implementation scope. The readable image passed programming verification and 22 powered restarts met the formal capture requirement. The original live-capture gap is superseded for project-level acceptance by the project-owner-approved buffered-evidence amendment. [Final report](PHASE2_STEP2.5_FINAL_REPORT.md)

**Step 2.5E status** — SOFTWARE-VERIFIED and HARDWARE-EVIDENCE-PASS for the isolated diagnostic scope. The separate coldboot diagnostic is implemented and all eight builds pass. The project owner authorized buffered startup evidence; no instructor approval artifact is evidenced. Live startup capture remains the published alternative.
**Step 2.5E hardware evidence** — Three cold captures supplied. Combined: 183 summaries, 1,812 valid samples, zero invalid/communication errors, six two-dump retrievals and 42 boot entries. The actual Capture C file differs from the previously supplied size/hash expectation and is preserved as-is.

**Step 2.6E.3A status** — PASS for the measured integrated hardware checkpoint. One recorded startup and 118 seconds of post-reset observation support environmental and optical operation. The Step 2.6E.3A trace covers one production hardware I2C2 user. [Hardware report](PHASE2_STEP2.6E3A_HARDWARE_REPORT.md)

**Status:** Phase 1 diagnostic foundation PASS; Phase 2 Step 2.1C PASS for defined software/address-probe scope: recovered upload transcript verifies ST-LINK programming/verification, and serial capture reports I2C_INIT=OK, I2C_IDLE=OK, and one 0x38 ACK. U8 part identification and electrical bus characterization remain open. The Step 1.9A evidence includes: the user-provided continuity capture has a startup banner followed by 120 consecutive one-second records through the 120-second runtime mark, and the target build plus 13 host checks pass. Broader assignment hardware/end-to-end criteria remain open or NOT TESTED. No hardware action was performed during this review.

| Test ID | Requirement IDs | Verification area / procedure | Expected result | Observed result | Evidence path | Pass/fail status |
|---|---|---|---|---|---|---|
| VER-01 | REQ-21–REQ-22 | AHT10 individual hardware test: acquire temperature and humidity; record units, setup, and repeatability. | Both valid measurements are demonstrated from the real sensor and documented; no fabricated samples. | Temperature and humidity acquired on the fitted board, including 62 consecutive valid readings in the continuous run. Exact AHT10/AHT21 identity unresolved | [Step 2.2C](PHASE2_STEP2.2_FINAL_REPORT.md) | PASS for acquisition / PARTIAL for named-part verification |
| VER-02 | REQ-21, REQ-23 | AP3216C individual hardware test: exercise light and proximity channels under controlled changes. | Both channels respond and are demonstrated with setup and limitations recorded. | Not run | None | NOT TESTED |
| VER-03 | REQ-21, REQ-24 | ICM20608 hardware test: stationary and controlled motion; capture acceleration, angular rate, and derived event. | Raw measurements are shown and the documented motion event distinguishes tested conditions repeatably. | Raw and scaled stationary readings, orientation-dependent axis changes, signed gyro excursions and five motion events are recorded. Calibration and combined operation remain open. | [Step 2.5C final report](PHASE2_STEP2.5_FINAL_REPORT.md) | PASS (isolated bench responsiveness) |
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
| HW-10 | I2C2 ICM20608-G | Probe PF0/PF1 and address 0x68 | Device is fitted and communicates with identifiable axes | 0x68 ACK, 0xAF ID and six-axis response recorded. Exact physical marking and board-axis mapping remain open. | [Step 2.5C](PHASE2_STEP2.5_FINAL_REPORT.md) | PASS for interface and functional response |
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

## Phase 2 Step 2.5A software verification

| ID | Check | Observed result |
|---|---|---|
| VER-35 | Reproduce baseline and run strict GCC host regression and IMU mocks | PASS. Baseline 567/567 checks. Final 1,478/1,478 including 911 new checks for identity and write gate, wake and readback, signed conversions, freshness and partial bursts, error paths, and motion. |
| VER-36 | Initial and clean builds of all six profiles and ELF inspection | PASS. The five prior profiles reproduce baseline sizes. The IMU diagnostic uses 928 B SRAM and 18,228 B flash. All ELFs retain ARM hard-float, startup and TIM6 symbols. |
| VER-37 | Physical ID, stationary and directed response, motion, reset recovery and at least 120 seconds of valid acquisition | CLOSED for isolated implementation scope. Normal powered reset and continuity pass; instructor-controlled formal acceptance is not claimed. |

[Software build evidence](evidence/phase2-step2.5-icm20608-build.txt) · [Manual hardware procedure](PHASE2_STEP2.5_HARDWARE_TEST.md)

### Optional Step 2.5 readable serial profile

Software-only check passed. The six existing GCC suites passed 1,478 assertions. The reporting suite added 51 assertions for interval boundaries and tick wrap, peaks, brief and sustained motion, invalid readings, recovered retry accounting and window reset. Both PlatformIO builds passed. The original `desksense_step2_icm20608` remained byte-identical at 928 B SRAM and 18,228 B flash. The readable profile uses 932 B SRAM and 18,492 B flash. Estimated worst-case summary length is 359 bytes within the 383-byte payload limit. Physical verification remains open.

```powershell
gcc -std=c11 -Wall -Wextra -Werror -pedantic -I include -DDESKSENSE_STEP2_ICM20608_BUILD=1 -DDESKSENSE_STEP2_ICM20608_READABLE_BUILD=1 src/icm20608.c src/icm20608_report.c tests/icm20608_report_test.c -o "$env:TEMP\desksense_icm20608_report_test.exe" -lm
& "$env:TEMP\desksense_icm20608_report_test.exe"
python -m platformio run -e desksense_step2_icm20608
python -m platformio run -e desksense_step2_icm20608_readable
```

## Step 2.5D bus recovery and reset reliability

| ID | Check | Observed result |
|---|---|---|
| VER-38 | Inspect pre-recovery full-rate continuity capture | Sequences 1562–2859 inclusive, 1,298 complete valid records, 130.991 s from 157,966 to 288,957 ms. Acquisition intervals 98–110 ms, mean 100.995 ms. Zero missing/duplicate records, clipping, communication errors or motion assertions. Mean magnitudes 1.025204 g and 3.303391 degrees/s. One partial leading row excluded. No startup banner in this capture. |
| VER-39 | Strict GCC suites before and after recovery change | PASS. Baseline 1,529/1,529. Final 1,838/1,838, including all existing checks and 309 additional I2C2 assertions for line control, bounded pulses, STOP, controller reset/readback and failed recovery. |
| VER-40 | Build all seven PlatformIO environments | PASS before and after. Zero compiler or linker warnings. SRAM unchanged. See table below. |
| VER-41 | Cold startup, repeated physical RESET and acquisition after actual recovery | PARTIAL overall. The 22 qualifying powered resets meet the requirement. The cold logs confirm acquisition resumption but miss startup checks. Automatic stuck-bus recovery remains INCONCLUSIVE. |

[Historical continuity capture](evidence/phase2-step2.5-hardware-serial.txt) was read and preserved. Its local SHA-256 was `7fcf259436aa3b27660be7f06760d427c585c7116ce071c9d22a153b93e76587` before and after the work. The supplied digest was `c916749ea229e6217e49f5b382a8c0869f47ac372293571ee7f8146c4b7bfa57`. Step 2.5C located the raw original with the supplied digest and proved that removing one extra carriage return per line reproduces the saved file byte for byte. The operator-reported stuck-bus event is separate from this continuity capture.

| PlatformIO environment | SRAM (B) | Baseline flash (B) | Step 2.5D flash (B) |
|---|---:|---:|---:|
| desksense_hw11 | 17,308 | 12,200 | 12,200 |
| desksense_step2_probe | 636 | 11,324 | 11,324 |
| desksense_step2_env | 764 | 12,824 | 12,824 |
| desksense_step2_i2c2_probe | 700 | 11,212 | 11,268 |
| desksense_step2_ap3216c | 924 | 14,872 | 14,928 |
| desksense_step2_icm20608 | 928 | 18,228 | 19,104 |
| desksense_step2_icm20608_readable | 932 | 18,492 | 19,368 |

[Manual reset procedure](PHASE2_STEP2.5_HARDWARE_TEST.md#step-25d-cold-and-warm-reset-verification)

## Step 2.5C final verification

| ID | Check | Observed result |
|---|---|---|
| VER-42 | Post-fix normal-operation continuity | PASS. 134 summaries over 133 s, 1,327 valid samples and zero invalid or failed I2C reads. Thirteen windows contain nine samples. |
| VER-43 | Step 2.5 ST-LINK programming verification | PASS. The readable image programmed and verified, the target reset, and PlatformIO reported SUCCESS in 3.355 s. The PowerShell NativeCommandError diagnostic is preserved. [Transcript](evidence/phase2-step2.5-post-fix-upload-readable.txt) |
| VER-44 | Automatic I2C2 recovery on a genuinely stuck bus | INCONCLUSIVE. Five historical SDA-low failures are preserved. The post-fix reset captures contain no stuck-bus event and no automatic recovery activation. Carry this item into Phase 6 integrated reliability. |
| VER-45 | Final software regression and evidence preservation | PASS. The prior 1,838 assertions and seven builds remain on record. Formal reset originals and exact evidence copies match the supplied hashes. |
| VER-46 | Powered restart acceptance | PASS. 24 successful restarts, 22 with at least ten complete summaries. The qualifying subset has 275 summaries and 2,729 valid samples. Zero startup failures, invalid samples, communication errors or recovery activations. |
| VER-47 | Cold-start acceptance | PARTIAL. Three resumptions, 336 valid samples, one clipped sample and zero communication errors. Missing on all three boots are the banner, idle and probe checks, identity, and initialization evidence. |
| VER-47E | Step 2.5E buffered cold-start evidence | CLOSED for project-level isolated scope: three cold trials, 183 summaries, 1,812 valid samples, no invalid/communication errors, and six complete two-dump retrievals. Project-owner authorization is recorded. Instructor approval, if applicable, remains separate. |
| VER-48 | Step 2.5E boot-record software diagnostic | SOFTWARE-VERIFIED. 75 cold-record tests pass. The ring supports chronology, overflow, reset flags, success/failure, and retrieval state. It is not a live UART capture. |
| VER-49 | Coldboot profile equivalence to live capture | PROJECT-OWNER APPROVED for project-level acceptance. Live startup capture remains the published alternative. Instructor approval is NOT EVIDENCED and remains separate if formal submission is instructor-controlled.
| VER-50 | Physical automatic I2C2 recovery | INCONCLUSIVE. The historical stuck-SDA fault did not recur in the Step 2.5E captures. No fault was induced.
| VER-51 | Step 2.6B integrated foundation build | PASS. Clean integrated build, 33,356 bytes RAM and 11,852 bytes Flash before mutex source. ELF has one main, 32 KiB ucHeap, scheduler/handler symbols and hard-float ABI. |
| VER-52 | Step 2.6C I2C2 mutex software synchronization | PASS. 50 new mutex assertions pass, including allocation, acquisition, timeout, owner mismatch, recursive attempt, release failure, pre-scheduler rejection, bounded timeout rejection and wrap-safe duration accounting. Final integrated build passes at 33,408 bytes RAM and 13,172 bytes Flash. Mock-only; no real FreeRTOS priority inheritance or hardware timing is claimed. |

[Step 2.5C final report and SHA-256 manifest](PHASE2_STEP2.5_FINAL_REPORT.md)

## Step 2.6D snapshot IPC

| ID | Check | Observed result |
|---|---|---|
| VER-53 | Host snapshot and latest-value queue semantics | PASS. 163 additional assertions, 2,126 total. Mock coverage includes each partial allocation failure, empty peeks, overwrite, timing and last-success metadata, independent optical channels, wraparound, event retention and failed-report acknowledgment. |
| VER-54 | Build and inspect all nine profiles | PASS. The integrated clean build uses 33,424 B SRAM and 13,336 B flash. One main, expected handlers, a hard-float ABI, the 32 KiB heap and startup queue/mutex entry points are confirmed. The isolated sizes match baseline. |
| VER-55 | Integrated on-board execution, concurrent shared I2C2 timing and IMU deadline | NOT TESTED. Queue and mutex tests are host mocks. Verify the corrected wait and handoff on target before concurrent I2C2 task use. |

[Step 2.6D build and host evidence](../verification/evidence/phase2-step2.6d-snapshot-ipc-build.txt)

## Step 2.6E.1 I2C2 mutex contention

| ID | Check | Observed result |
|---|---|---|
| VER-56 | Reproduce and correct normal contention in host regressions | PASS. Before correction the new busy-mutex regression failed on the old early owner-mismatch branch. After correction 333 mutex assertions and 2,409 total checks passed. Mocked interleavings cover successful waiting and handoff, timeout, zero wait, failed release, ownership and tick wrap. |
| VER-57 | All nine builds and clean integrated ELF | PASS. All memory sizes match Step 2.6D. The integrated image uses 33,424 B SRAM and 13,336 B flash with a 32 KiB heap. Expected handlers and snapshot IPC startup remain linked. |
| VER-58 | Real scheduling, exclusive ownership, bounded timeout and priority inheritance | NOT TESTED. Use the [runtime contention procedure](../documentation/INTEGRATED_FIRMWARE_DESIGN.md#later-runtime-contention-verification) in an authorized hardware stage. |

[Step 2.6E.1 evidence](../verification/evidence/phase2-step2.6e1-mutex-contention.txt)

## Step 2.6E.2 environmental acquisition

| ID | Check | Observed result |
|---|---|---|
| VER-59 | Environmental task, absolute scheduling and snapshot publication | PASS. 35 new assertions and 2,444 total. Host tests exercise the real driver with mocked bus transactions, delays and publication, including failed readiness, stale/invalid state, wrap and overruns. |
| VER-60 | Nine-profile and clean integrated build | PASS. 33,428 B SRAM, 18,040 B flash. The environmental task, AHT driver and PE0/PE1 adapter are linked with the existing scheduler handlers and 32 KiB heap. Isolated images match baseline sizes. |
| VER-61 | Integrated environmental acquisition on target | NOT TESTED. Measure release jitter, completion timing, stack/heap margin and serial behavior. Validate PE0/PE1 timing under preemption. |

[Step 2.6E.2 verification evidence](../verification/evidence/phase2-step2.6e2-environmental-task-build.txt)

## Step 2.6E.3 optical acquisition

| ID | Check | Observed result |
|---|---|---|
| VER-62 | Optical acquisition, mutex boundaries and snapshot validity | PASS in host software. 61 new assertions and 2,505 total. The real AP3216C driver runs with mocked hardware, RTOS ownership and publication. Checks include guarded low/high reads and mode readback, startup and initialization failures, independent channel timestamps and overflow, timeout, skipped releases and tick wrap. |
| VER-63 | Build all nine profiles, clean integrated image and bounded diagnostics | PASS. 33,532 B SRAM, 26,004 B flash and the existing 32 KiB heap. ELF checks confirm both producers, actual I2C2 acquire/release, startup recovery and scheduler symbols. All eight isolated memory reports match the baseline. The UART host harness checked record sizes, value gating and timeout resynchronization. |
| VER-64 | Integrated sensors, physical I2C2 and future motion deadline | Step 2.6E.3A verifies startup, integrated sensor behavior, observed heap and stack margins, and uncontended I2C2 timing. Shared-bus contention and the future IMU deadline need separate target evidence. Physical automatic recovery remains INCONCLUSIVE. |

[Step 2.6E.3 evidence](evidence/phase2-step2.6e3-optical-task-build.txt)

## Step 2.6E.3A integrated hardware checkpoint

| ID | Check | Observed result |
|---|---|---|
| VER-65 | Program and start the integrated image | PASS. ST-LINK programming and verify passed. The post-reset banner and I2C2 status report high lines, no BUSY and no recovery activation. |
| VER-66 | Sensor response and approximately two-minute continuity | PASS. 119 consecutive health records over 118 seconds, 119 complete environmental reports with 60 unique valid snapshots, and 118 complete optical groups. Repeated light and object response is documented. Zero reported errors, deadline misses, skipped periods or faults. |
| VER-67 | Runtime resources and uncontended mutex instrumentation | PASS for the observed workload. Free and minimum-ever free heap remained 24,512 B. Post-reset stack margins were 1,020 B environmental, 1,464 B optical, and 1,680 B health reporter. All complete optical timing records show wait 0, held 6, maximum hold 2 and I/O 0 ticks. |
| VER-68 | Target contention, handoff, timeout and priority inheritance | Functional PASS on the separate test mutex. See VER-71 and VER-72 for actual target evidence and the observation-duration deviation. |

[Hardware report, exclusions and evidence hashes](PHASE2_STEP2.6E3A_HARDWARE_REPORT.md)

## Step 2.6E.3B isolated mutex diagnostic

| ID | Check | Observed result |
|---|---|---|
| VER-69 | Contention result aggregation and trace boundaries | PASS in software. All 55 new checks and 2,505 baseline assertions pass. An additional host UART harness verified the output bound, resynchronization and in-order retry of 200 trace events after two forced send timeouts. |
| VER-70 | Ten profile builds and clean integrated images | PASS. All nine original firmware binaries match the baseline. Both clean integrated-profile builds pass. Diagnostic ELF links all three tasks, the supported priority/notification APIs and kernel mutex paths. Diagnostic size is 36,916 B SRAM and 31,468 B flash. Heap reservation remains 32 KiB. |
| VER-71 | Target synthetic contention and sensor continuity | Functional PASS. All ten repetitions, 200 trace events, ten measured 50-tick timeouts, twenty priority restorations and continuing sensor acquisition independently verified. The separate test mutex leaves physical shared I2C2 timing and the IMU deadline open. |
| VER-72 | Planned observation and post-verdict continuity | 63 seconds of uptime against the 65-second minimum, with 62 seconds between first and last health records. Sixteen post-verdict records exceed the required ten. The project owner authorized proceeding with Step 2.6E.4 software integration while the original criterion and deviation remain recorded. [Hardware report](PHASE2_STEP2.6E3B_HARDWARE_REPORT.md) |

[Software evidence](evidence/phase2-step2.6e3b-contention-build.txt) · [Manual hardware test](PHASE2_STEP2.6E3B_HARDWARE_TEST.md)

## Step 2.6E.4 integrated motion acquisition

| ID | Check | Result |
|---|---|---|
| VER-73 | Integrated ICM identity/configuration, guarded reads, failures, timing and event handling | SOFTWARE PASS. 72 motion-task assertions exercise the real driver with mocked bus and RTOS timing. 39 formatter assertions cover freshness, bounds, wrap and timeout cursor retention. All 2,671 assertions pass. |
| VER-74 | Ten firmware builds, clean integrated ELF and binary comparison | SOFTWARE PASS. Production links all three sensor tasks and excludes synthetic contention. SRAM 33,552 B, flash 33,064 B, FreeRTOS heap reservation 32 KiB. Nine other firmware binaries match their baseline and previously recorded SHA-256 values. |
| VER-75 | Concurrent production hardware I2C2, motion response, and scheduling/memory margins | TARGET PENDING. Record actual wait, hold and response distributions, sequence continuity, motion assert/clear response, errors, missed deadlines, skipped releases, and stack and heap margins in Step 2.6E.5. |

[Software evidence](evidence/phase2-step2.6e4-motion-task-build.txt) · [Step 2.6E.5 target plan](../documentation/INTEGRATED_FIRMWARE_DESIGN.md#step-26e5-concurrent-acquisition-verification-plan)
