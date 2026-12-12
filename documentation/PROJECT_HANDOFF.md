# DeskSense project handoff

## Project objective

Plan and ultimately build DeskSense, an IoT-based study-workspace condition monitoring and control system for BCA182 Project 2, using the specified RT-Spark Spark-1 STM32F407ZGT6, STM32Cube HAL/LL, FreeRTOS, onboard Wi-Fi/MQTT, InfluxDB, and Grafana.

## Source of truth

The reconciled source is the architect-reviewed, page-by-page summary of `BCA182 - Project 2.pdf`, pages 1–8. The original PDF was not personally inspected by this agent and is intentionally not required in the repository. The summary supplies the requirements, seven-category 100-point rubric, and D1–D5 deliverables.

Official manufacturer documentation and the exact physical board revision must establish fitted modules, buses, pin mappings, and electrical limits. Do not infer these from this handoff.

For Phase 1 Step 1.3, the schematic baseline is the architect-reviewed `RT-Spark-schematic-HW1.1.pdf`, dated June 10, 2023, pages 1–10, drawing author StackYuan at RT-Thread. This agent did not inspect the schematic PDF. Schematic-derived data remains physically unverified.

## Required technology and constraints

- RT-Spark Spark-1 STM32F407ZGT6.
- VS Code and PlatformIO.
- STM32Cube HAL/LL; FreeRTOS with a correctly configured portable layer; no Arduino framework.
- All fitted sensors; AHT10, AP3216C, ICM20608 with meaningful derived motion event.
- Relevant onboard inputs, indicators, communication, storage; onboard Wi-Fi and bidirectional MQTT.
- At least two remote commands, validation, acknowledgment of actual output state, and local input with documented priority.
- InfluxDB persistence; Grafana current/historical monitoring; concurrent sensing/communication/control; network recovery.
- At least 30 minutes continuous operation and at least 10 command-response trials with min/median/max latency.
- Actual hardware evidence, reproducible GitHub repository, and laboratory report.
- Original implementation only. Do not clone, fork, download, or copy LabSentinel implementation code, identifiers, application logic, dashboard layout, or documentation.
- Use official sources and properly licensed dependencies; record versions and licenses. Never expose credentials.

## Architecture decisions

- Only a high-level, original proposed architecture exists in `ARCHITECTURE.md`.
- Sensor-to-FreeRTOS-to-MQTT-to-ingestion/InfluxDB-to-Grafana data flow is a planning model.
- A serialized control arbiter and actual-state acknowledgment are proposed design approaches; command format, priority, scheduling, and startup/failure policies remain provisional.
- A custom `desksense_hw11` PlatformIO manifest/configuration and STM32Cube/FreeRTOS diagnostic firmware exist. Step 1.9A validates the defined diagnostic-foundation scope using user-provided serial evidence; most schematic mappings remain physically unverified.
- Schematic pin mappings are documented in `PIN_MAPPING.md`; no schematic mapping is physically verified.
- Open discrepancy: assignment requires AHT10, but schematic U8 is labeled AHT21.
- Open uncertainty: RW007 firmware, boot-selection sequence, and transport protocol are not established.

## Current implementation status

- Phase 0 and the defined Phase 1 diagnostic-foundation scope through Step 1.9A are complete.
- The new continuity capture has one startup banner followed by 120 consecutive one-second records through the 120-second runtime mark.
- The earlier 368-record capture remains preserved at `verification/phase1-step1.8-hardware-serial.txt`; its analysis is historical and separate from the new result.
- The `desksense_hw11` build and all 13 documented host checks pass.
- This evidence applies only to the diagnostic image. No sensor, network, backend, dashboard, or application behavior is claimed. Phase 2 has not started.

## Hardware and environment uncertainties

- Exact physical board revision and MCU marking are not independently documented; the banner reports the configured `STM32F407ZGT6` target.
- User-provided host evidence identifies COM5 as STLink Virtual COM Port, VID:PID `0483:374B`; this identifies the VCP enumeration but is not a unique device serial number or a substitute for a physical-marking record.
- Firmware reports PLL/system clock fields; no independent clock measurement is recorded.
- LED visibility is user-reported; the 250 ms/1000 ms cadence has not been instrumented.
- The diagnostic capture is two minutes long and does not satisfy the 30-minute integrated reliability requirement, which belongs to Phase 6. Sensor, network, and application behavior remain unimplemented or unverified.
- AHT10/AHT21 and RW007 firmware/boot/protocol remain unresolved.

## Remaining evidence limits and later-phase requirements

1. Exact physical board revision and MCU package marking remain unconfirmed; the banner reports the configured target. The original upload transcript is unavailable.
2. LED operation was observed by the user; precise physical LED timing was not instrument-measured. PLL and bus values are firmware-reported; oscillator accuracy was not independently measured.
3. The 30-minute full-system reliability requirement belongs to Phase 6 and is not a blocker to diagnostic-foundation closure.
4. Broader assignment hardware/application requirements remain open. Phase 1 closure here applies only to the defined diagnostic foundation; Phase 2 remains unstarted.

## Completed and pending work

**Completed:** Diagnostic-foundation closure through Step 1.9A. The new capture shows 120 continuous post-banner records, zero faults, stable heap, and task-stack high-water margins. Reproduced build: RAM 17,308/131,072 bytes; flash 12,200/1,048,576 bytes. Host test: 13 checks passed. See `verification/PHASE1_FINAL_REPORT.md`.

**Remaining:** Preserve the board-marking, upload-transcript, LED-timing, and independent clock-accuracy limitations. Complete broader hardware/application requirements in their planned phases. Start Phase 2 only after separate authorization; its first sensor milestone is resolving U8 identity and compatibility.

## Next recommended action

The diagnostic-foundation closure is documented. The next planned implementation milestone is Phase 2 temperature/humidity sensor integration, beginning with U8 model identity and protocol compatibility. Schematic facts are U8 labeled AHT21, assignment AHT10, 7-bit address `0x38`, software I2C SCL `PE0`, SDA `PE1`; the shared address does not identify the exact model. Phase 2 remains unstarted and requires separate authorization. No driver was implemented here.

## Instructions for future AI agents

Read this file plus `PROJECT_REQUIREMENTS.md`, `ROADMAP.md`, and `PROGRESS.md` before implementation. Inspect Git state and preserve user files. Work only on the authorized phase/step; do not infer requirements or board mappings; keep provisional decisions labeled. Do not install software, alter global settings, commit, push, flash, or proceed to another phase without approval. Use real test results only and update progress/handoff/verification after authorized implementation.
