# Development roadmap

This roadmap is based on the architect-reviewed summary of the eight-page assignment. Requirement IDs refer to `PROJECT_REQUIREMENTS.md`; the original PDF is not required in the repository.

## Phase 0 — Repository creation

- **Objective:** Establish and inspect the project repository.
- **Dependencies:** Project workspace and repository access.
- **Sequential tasks:**
  1. Confirm repository root, Git status, current branch, and remote.
  2. Preserve existing files and record the starter state.
- **Requirement IDs:** REQ-23.
- **Expected deliverables:** Initialized GitHub repository; baseline files retained.
- **Verification:** `git status`, `git branch --show-current`, `git remote -v`; confirm no unreviewed changes are overwritten.
- **Completion gate:** Repository exists, its state is understood, and user data is preserved.
- **Current status:** Repository creation confirmed; no implementation claim.

## Phase 1 — System design and environment setup

- **Objective:** Complete source-grounded requirements, design, inventory, documentation, and approved tooling setup.
- **Dependencies:** Phase 0; reconciled assignment summary; official board documentation; human approval before setup changes.
- **Sequential tasks:**
  1. Reconcile all eight supplied assignment pages, conditional clauses, rubric, and five deliverables.
  2. Reconcile requirement IDs, roadmap, architecture, inventory, and verification matrix.
  3. Verify official board/module documentation and fitted hardware inventory.
  4. Confirm compatible VS Code, PlatformIO CLI/core, board target, and tool versions.
  5. Only after approval, prepare a reproducible project configuration; do not guess a board target or pin map.
- **Requirement IDs:** REQ-01–REQ-19, REQ-28–REQ-32, REQ-77–REQ-90.
- **Expected deliverables:** Final requirements traceability, approved architecture, verified hardware inventory, sources register, and documented environment/configuration.
- **Verification:** Page-by-page source-summary audit; manufacturer-source checks; environment/version inventory; clean-clone setup check after configuration is authorized.
- **Step 1.4 verification:** Completed read-only checks for Git, Python, VS Code, PlatformIO, STM32 platform/framework/toolchain/OpenOCD, board manifests, STM32Cube assets, bundled FreeRTOS availability, PnP devices, and serial ports.
- **Step 1.5 verification:** Created a project-owned ZGT6 board manifest, PlatformIO STM32Cube environment, HAL clock/initialization foundation, startup/linker selection, and successful initial/clean compile evidence. No upload target was executed.
- **Step 1.6 verification:** Added a compile-only FreeRTOS V10.3.1 GCC ARM_CM4F bootstrap, two periodic diagnostic tasks, hooks, and TIM6 HAL timebase; initial and clean builds passed. No upload or physical execution occurred. See FREERTOS_DESIGN.md and verification/evidence/phase1-step1.6-freertos-build.txt.
- **Step 1.7 verification:** Added compile-only active-low PF12/PF11 LED control, USART1 PA9/PA10 diagnostics, startup clock/version banner, periodic runtime telemetry, and hardware-independent formatter/tick-wrap tests. Initial/clean builds and 13 checks passed; no upload or physical execution occurred. See FREERTOS_DESIGN.md and verification/evidence/phase1-step1.7-led-uart-build.txt.
- **Step 1.8 hardware verification:** User-reported upload, LED operation, and USART capture are documented in `verification/PHASE1_STEP1.8_HARDWARE_TEST.md`; the raw capture provides runtime records. Upload transcript, exact board markings, measured LED cadence, and broad peripheral behavior are not established.
- **Step 1.9 final review:** Completed documentation review, target build, host tests, and analysis of the earlier raw log.
- **Step 1.9A final evidence validation:** The new capture passed startup-to-120-second diagnostic continuity; the current target build and 13 host checks were reproduced. Phase 1 is closed for the defined diagnostic-foundation scope only. See `verification/PHASE1_FINAL_REPORT.md`.
- **Completion gate:** Diagnostic foundation is complete. Assignment-wide hardware/application requirements remain in the traceability matrix and later phase gates; unresolved physical facts are not promoted to implementation claims.
- **Current status:** Phase 1 diagnostic foundation is complete. Architect-reviewed user photographs identify PCB revision HW: V1.1; MCU marking, independent clock/LED measurements, and broader application behavior remain unresolved. Phase 2 Step 2.1C probe scope is complete. Step 2.2C passed its isolated measurement scope. U8 identity remains open.

## Phase 2 — Onboard hardware integration

- **Objective:** Integrate the MCU, FreeRTOS port, fitted sensors, and relevant onboard peripherals.
- **Dependencies:** Completed Phase 1 diagnostic foundation; separately authorized Phase 2 scope; confirm model-specific hardware evidence before selecting each driver.
- **Sequential tasks:**
  1. Resolve U8 identity before driver selection: schematic labels AHT21 while the assignment requires AHT10. Confirm the physical marking or other reliable model-specific evidence and protocol compatibility.
  2. Preserve connection facts for investigation: 7-bit address `0x38`, software I2C SCL `PE0`, SDA `PE1`. The shared address alone does not identify the model.
  3. Establish the STM32Cube HAL/LL build and verified FreeRTOS portable layer without Arduino.
  4. Preserve the verified environmental measurement path. Keep model-specific initialization gated on part identity and authoritative protocol details. Prepare hardware I2C2 for the AP3216C and ICM20608 peripherals.
  5. Define and test a meaningful motion event.
  6. Integrate relevant onboard inputs, indicators, communications, and storage using source-verified mappings.
  7. Define local control behavior and priority.
- **Requirement IDs:** REQ-01, REQ-03–REQ-11, REQ-15, REQ-18.
- **Expected deliverables:** Buildable firmware foundation, sensor/peripheral test records, verified mapping, and hardware evidence.
- **Verification:** Build and targeted software checks plus separate physical tests for each fitted component; retain real readings/evidence.
- **Completion gate:** Every fitted sensor is accounted for and demonstrated; relevant peripherals and FreeRTOS behavior are verified on target; no unverified mappings.

- **Step 2.1 / Step 2.1C:** Software I2C core, STM32 open-drain adapter, native tests, and isolated probe image pass software validation. User-provided serial evidence reports I2C initialization and idle checks passing and one ACK at 0x38 through the configured PE0/PE1 probe. Architect-reviewed user photos report PCB HW: V1.1. U8 identity and measurements remain unknown; the recovered original upload transcript and serial capture satisfy Step 2.1C evidence acceptance, so the defined milestone scope is PASS. See documentation/ENVIRONMENTAL_SENSOR_DESIGN.md, verification/PHASE2_STEP2.1_HARDWARE_TEST.md, and verification/PHASE2_STEP2.1_FINAL_REPORT.md.

## Phase 3 — Wi-Fi and MQTT communication

- **Objective:** Provide resilient bidirectional communication and validated remote control.
- **Dependencies:** Phase 2 gate; confirmed Wi-Fi module/interface and broker design; approved, protected credentials.
- **Sequential tasks:**
  1. Bring up onboard Wi-Fi using verified documentation.
  2. Establish MQTT connection, reconnect behavior, topic/message contract, and telemetry publishing.
  3. Implement and validate at least two distinct remote control commands.
  4. Acknowledge command result using actual output state.
  5. Test local-versus-remote priority and network-loss behavior.
- **Requirement IDs:** REQ-12–REQ-15, REQ-18–REQ-19.
- **Expected deliverables:** MQTT contract and implementation, command validation/acknowledgments, and connection recovery evidence.
- **Verification:** Broker-side telemetry; valid/invalid/unauthorized command trials; measured output state; disconnect/reconnect and local-control tests.
- **Completion gate:** Both directions work on hardware; command policy is deterministic; errors and actual state are observable; recovery is demonstrated.

## Phase 4 — Backend and InfluxDB logging

- **Objective:** Persist device telemetry as queryable time-series data.
- **Dependencies:** Phase 3 telemetry contract; approved backend/ingestion design; licensed and versioned dependencies.
- **Sequential tasks:**
  1. Define ingestion path and timestamp/measurement/field/tag schema.
  2. Implement or configure the ingestion service.
  3. Persist readings in InfluxDB and handle transient service/network failures.
  4. Verify stored data and document setup without exposing secrets.
- **Requirement IDs:** REQ-16, REQ-19, REQ-23, REQ-25.
- **Expected deliverables:** Ingestion service/configuration, documented schema, InfluxDB data, setup and recovery tests.
- **Verification:** Query persisted timestamps and values; restart/reconnect tests; clean setup from documented instructions.
- **Completion gate:** Real telemetry is durably queryable and service setup/recovery behavior is documented.

## Phase 5 — Grafana monitoring and control interface

- **Objective:** Present current/historical data and remote controls.
- **Dependencies:** Phase 4 verified data model; Phase 3 command contract; safe credential handling.
- **Sequential tasks:**
  1. Design an original, requirement-focused monitoring interface.
  2. Visualize current sensor values and historical time ranges from InfluxDB.
  3. Expose at least two distinct remote controls through the approved command path.
  4. Show command result and reported actual output state.
- **Requirement IDs:** REQ-13–REQ-17.
- **Expected deliverables:** Original Grafana dashboard/interface and configuration documentation.
- **Verification:** Compare dashboard values against persisted data; test controls and state acknowledgments; confirm historical queries.
- **Completion gate:** Current and historical monitoring work, controls are usable, and acknowledgments reflect actual state.

## Phase 6 — System testing and reliability

- **Objective:** Verify integrated behavior, timing, recovery, and sustained operation.
- **Dependencies:** Phases 2–5 integrated; real target and backend available; test/evidence plan approved.
- **Sequential tasks:**
  1. Exercise all sensors/peripherals and end-to-end telemetry.
  2. Test FreeRTOS concurrency, timing, and inter-task communication.
  3. Test valid, invalid, and unauthorized commands; local control; and actual-state responses.
  4. Test network disconnection/recovery and safe local operation.
  5. Run at least 10 command-response trials and calculate minimum, median, and maximum latency.
  6. Run at least 30 minutes continuously and record resets, gaps, and anomalies.
- **Requirement IDs:** REQ-62–REQ-75.
- **Expected deliverables:** Completed verification matrix, raw/derived test results, and actual hardware evidence.
- **Verification:** Execute each procedure in `verification/VERIFICATION.md`; keep software and physical results distinct.
- **Completion gate:** All mandatory criteria have evidence; failures and limitations are disclosed; no fabricated or unrepeatable results.

## Phase 7 — Documentation and final submission

- **Objective:** Produce source-aligned, reproducible project documentation and submission materials.
- **Dependencies:** Phases 1–6; verified assignment deliverables and rubric.
- **Sequential tasks:**
  1. Reconcile final implementation and results with each requirement and rubric row.
  2. Complete the laboratory report using actual methods, results, limitations, and evidence.
  3. Prepare the report sections for application problem, architecture, hardware inventory, FreeRTOS design, MQTT schema, InfluxDB schema, Grafana panels, and local/remote control without adding claimed results.
  4. Verify repository setup from a clean clone and review dependency/source licenses.
  5. Assemble D1–D5, the five reconciled submission deliverables.
- **Requirement IDs:** REQ-16, REQ-59, REQ-77–REQ-79 and all rubric/verification acceptance requirements.
- **Expected deliverables:** D1 working prototype, D2 GitHub repository, D3 laboratory report, D4 photographs/screenshots, and D5 verification matrix.
- **Verification:** Clean-clone reproducibility; requirement/rubric/deliverable audit; evidence and secret review.
- **Completion gate:** All five deliverables are complete and reviewed; rubric total is confirmed as 100; human approves final submission.


### Step 2.2C closed for isolated environmental acquisition

- Added isolated `desksense_step2_env`, an original AHT candidate driver/software-I2C adapter, and host tests. It fails closed if the candidate ready mask is absent and sends no model-specific initialization writes.
- Strict host suites pass 71 AHT checks, 48 software-I2C checks, and 13 diagnostic checks. Clean builds of `desksense_hw11`, `desksense_step2_probe`, and `desksense_step2_env` pass.
- Both captures report calibrated readiness. Each post-reset sequence was contiguous and valid. U8 identity, electrical characterization and calibrated accuracy remain open. [Closure report](../verification/PHASE2_STEP2.2_FINAL_REPORT.md)

- **Reproducible Step 2.2 validation (2026-12-12):** Strict GCC host checks: 71 AHT + 48 software-I2C + 13 diagnostic passed. Clean target builds: desksense_hw11 17,308 B RAM / 12,200 B Flash; desksense_step2_probe 636 B / 11,324 B; desksense_step2_env 764 B / 12,824 B. The candidate is software-only and creates no FreeRTOS tasks. Evidence is in verification/evidence/phase2-step2.2-environmental-driver-build.txt.
- **Step 2.3C complete.** Logical I2C2 idle checks and three physical address ACKs passed. [Step 2.3C final report](../verification/PHASE2_STEP2.3_FINAL_REPORT.md)
- **Step 2.4C complete.** The saved AP3216C diagnostic captures and operator-confirmed tests verify isolated acquisition, preliminary ALS/PS response and post-reset continuity. [Final report](../verification/PHASE2_STEP2.4_FINAL_REPORT.md)
- **Step 2.5C reassessed, formal status PARTIAL.** Isolated IMU acquisition, bench motion response, ST-LINK programming and 22 qualifying powered restarts are verified. Only the three complete cold-start captures remain mandatory for formal closure. Physical automatic bus clear carries into Phase 6 reliability. [Final report](../verification/PHASE2_STEP2.5_FINAL_REPORT.md)
- **Step 2.5F final acceptance.** Project-owner authorization permits buffered startup evidence for project-level acceptance. Three captures contain 183 summaries and 1,812 valid samples with six complete boot-record dumps. No instructor approval artifact is evidenced. Formal instructor-controlled closure remains separate; physical bus-clear recovery remains INCONCLUSIVE.
- **Step 2.6B complete.** The ninth integrated environment and one foundation task are software-verified. Existing environments remain unchanged and the integrated heap is isolated at 32 KiB. No sensor task, snapshot, mutex, or production reporter was added.
- **Step 2.6C complete for synchronization foundation.** A priority-inheritance mutex wrapper is added and host-tested. Production I2C2 task use, snapshots, and sensor integration remain pending later authorization.
- **Step 2.6D software-verified.** Typed latest-value environmental, optical and motion IPC is prepared. The next authorized acquisition work can use these interfaces. Concurrent I2C2 use requires target contention verification. [Snapshot design](INTEGRATED_FIRMWARE_DESIGN.md#step-26d-typed-snapshots-and-ipc)

- **Step 2.6E.1 software-verified.** Ordinary mutex contention now reaches the bounded FreeRTOS wait. Target contention and priority inheritance verification remain pending. Step 2.6E.2 now adds the environmental producer. [Verification plan](INTEGRATED_FIRMWARE_DESIGN.md#later-runtime-contention-verification)

- **Step 2.6E.2 software-verified.** The environmental candidate uses its own FreeRTOS task and software I2C bus. It publishes validity, timings and failures through snapshot IPC. Target environmental operation still needs evidence. [Integrated design](INTEGRATED_FIRMWARE_DESIGN.md#step-26e2-environmental-acquisition)

- **Step 2.6E.3 software-verified.** The AP3216C task uses bounded I2C2 mutex ownership and independent optical channel validity. The environmental task stays on software I2C. Step 2.6E.3A subsequently verified single-optical integrated operation. Target mutex contention remains to be verified before concurrent IMU use. Motion software integration requires separate authorization. [Integrated design and target checks](INTEGRATED_FIRMWARE_DESIGN.md#step-26e3-optical-acquisition)

- **Step 2.6E.3A hardware checkpoint PASS.** Programming and startup are evidenced. 119 consecutive health records span 118 seconds, with valid environmental and optical acquisition and a measured resource margin. Step 2.6E.3B covers target contention and priority inheritance separately. [Hardware report](../verification/PHASE2_STEP2.6E3A_HARDWARE_REPORT.md) · [Step 2.6E.3B plan](INTEGRATED_FIRMWARE_DESIGN.md#step-26e3b-target-contention-diagnostic-plan)

- **Step 2.6E.3B functional hardware PASS.** All ten repetitions and 200 events demonstrate handoff, timeout and priority inheritance on the separate test mutex. The 63-second capture falls two seconds short of the planned observation and awaits owner disposition. [Hardware report](../verification/PHASE2_STEP2.6E3B_HARDWARE_REPORT.md)

- **Step 2.6E.4 software-verified.** Production includes the guarded IMU producer and timing instrumentation. The nine other firmware binaries match the prior evidence. Step 2.6E.5 will measure combined acquisition, shared I2C2 timing, and 100 ms motion response on target after separate authorization. [Motion plan](INTEGRATED_FIRMWARE_DESIGN.md#step-26e4-motion-acquisition-plan)
