# Verification matrix

**Initial status:** Every test below is **NOT TESTED**. This is documentation-only; no firmware was built, no board was flashed, and no physical evidence or readings were collected. Expected results describe future acceptance targets, not observed outcomes. Requirement IDs refer to `documentation/PROJECT_REQUIREMENTS.md`. The source baseline is the architect-reviewed eight-page assignment summary; the original PDF is not required in the repository.

| Test ID | Requirement IDs | Verification area / procedure | Expected result | Observed result | Evidence path | Pass/fail status |
|---|---|---|---|---|---|---|
| VER-01 | REQ-21–REQ-22 | AHT10 individual hardware test: acquire temperature and humidity; record units, setup, and repeatability. | Both valid measurements are demonstrated from the real sensor and documented; no fabricated samples. | Not run | None | NOT TESTED |
| VER-02 | REQ-21, REQ-23 | AP3216C individual hardware test: exercise light and proximity channels under controlled changes. | Both channels respond and are demonstrated with setup and limitations recorded. | Not run | None | NOT TESTED |
| VER-03 | REQ-21, REQ-24 | ICM20608 hardware test: stationary and controlled motion; capture acceleration, angular rate, and derived event. | Raw measurements are shown and the documented motion event distinguishes tested conditions repeatably. | Not run | None | NOT TESTED |
| VER-04 | REQ-20, REQ-26–REQ-27 | Inventory and fitted peripheral test for every component confirmed by board sources: buttons, LEDs/RGB, buzzer, LCD, matrix, IR receiver, Wi-Fi, RTC, Flash, microSD, and any additional module. | Each fitted/relevant item is identified, mapped from a verified source, and individually demonstrated or explicitly dispositioned with evidence. | Not run; fitted parts unverified | None | NOT TESTED |
| VER-05 | REQ-11–REQ-12, REQ-17, REQ-29–REQ-32 | Build and target test for STM32Cube HAL/LL, FreeRTOS portable layer, and absence of Arduino framework. | Reproducible non-Arduino build succeeds for the verified board target; FreeRTOS port starts correctly on hardware. | Not run | None | NOT TESTED |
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
