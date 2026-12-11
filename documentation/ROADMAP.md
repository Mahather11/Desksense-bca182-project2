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
- **Completion gate:** Human-reviewed requirements and design; board details and toolchain compatibility verified; no unresolved target or pin assumptions.
- **Current status:** Phase 1, Step 1.2B reconciliation complete. Official board-source checks remain pending; stop here for human review before implementation.

## Phase 2 — Onboard hardware integration

- **Objective:** Integrate the MCU, FreeRTOS port, fitted sensors, and relevant onboard peripherals.
- **Dependencies:** Phase 1 gate; confirmed board target, hardware inventory, official pin/interface documentation, and approved implementation scope.
- **Sequential tasks:**
  1. Establish STM32Cube HAL/LL project build and verified FreeRTOS portable layer without Arduino.
  2. Bring up and independently test each identified fitted sensor.
  3. Demonstrate AHT10 temperature/humidity, AP3216C light/proximity, and ICM20608 acceleration/gyroscope.
  4. Define and test a meaningful motion event.
  5. Integrate relevant onboard inputs, indicators, communications, and storage with actual pin mapping from sources.
  6. Define local control behavior and priority.
- **Requirement IDs:** REQ-01, REQ-03–REQ-11, REQ-15, REQ-18.
- **Expected deliverables:** Buildable firmware foundation, sensor/peripheral test records, verified mapping, and hardware evidence.
- **Verification:** Build and targeted software checks plus separate physical tests for each fitted component; retain real readings/evidence.
- **Completion gate:** Every fitted sensor is accounted for and demonstrated; relevant peripherals and FreeRTOS behavior are verified on target; no unverified mappings.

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
