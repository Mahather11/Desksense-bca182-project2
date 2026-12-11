# DeskSense project handoff

## Project objective

Plan and ultimately build DeskSense, an IoT-based study-workspace condition monitoring and control system for BCA182 Project 2, using the specified RT-Spark Spark-1 STM32F407ZGT6, STM32Cube HAL/LL, FreeRTOS, onboard Wi-Fi/MQTT, InfluxDB, and Grafana.

## Source of truth

The reconciled source is the architect-reviewed, page-by-page summary of `BCA182 - Project 2.pdf`, pages 1–8. The original PDF was not personally inspected by this agent and is intentionally not required in the repository. The summary supplies the requirements, seven-category 100-point rubric, and D1–D5 deliverables.

Official manufacturer documentation and the exact physical board revision must establish fitted modules, buses, pin mappings, and electrical limits. Do not infer these from this handoff.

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
- No target configuration, pin assignment, dependency, or firmware implementation has been created.

## Current implementation status

- Phase 0 repository creation is confirmed.
- Phase 1, Step 1.2B requirements reconciliation is complete.
- No firmware, drivers, FreeRTOS integration, Wi-Fi/MQTT, backend, dashboards, or tests have been implemented.
- No board was flashed or physically verified. Every verification procedure remains NOT TESTED.

## Hardware and environment uncertainties

- Exact board revision and complete fitted component list are unverified.
- Interfaces, pin mappings, GPIO polarity, voltage/current limits, and module identities beyond task-brief names are unverified.
- Git is available (2.55.0.windows.5); Python is available (3.14.0); VS Code is available (1.150.0).
- PlatformIO Core 6.2.0 runs through `python -m platformio`; standalone `pio` and `platformio` commands are not on PATH. Read-only global inventory includes `ststm32` 20.0.0, `framework-stm32cubef4` 1.28.3, and `toolchain-gccarmnoneeabi` 1.70201.0. No board target or project compatibility has been verified.
- Serial-port enumeration via pySerial returned no ports. This is only an observation from the current environment, not evidence that the hardware lacks a port.
- No dependency has been installed by this task.

## Known blockers

1. Official Spark-1/module documentation absent: cannot verify complete onboard inventory or any pin/interface mapping.
2. PlatformIO board-target compatibility not yet verified for this specific board.
3. Hardware and test evidence are absent by design at this documentation-only stage.

## Completed and pending work

**Completed:** Repository inspection; environment observation; full requirements reconciliation; rubric and deliverables; roadmap; provisional architecture; hardware inventory template; progress/handoff; source register; verification matrix; persistent Copilot instructions; `.gitignore`.

**Pending:** Human provides official board references; human reviews Step 1.2B; target/toolchain compatibility and pin mapping are confirmed; subsequent phases begin only when explicitly authorized.

## Next recommended action

Obtain the official Spark-1 manual/schematic/BOM for the actual board revision. Obtain human review of Step 1.2B, then proceed to Step 1.3 only with explicit approval.

## Instructions for future AI agents

Read this file plus `PROJECT_REQUIREMENTS.md`, `ROADMAP.md`, and `PROGRESS.md` before implementation. Inspect Git state and preserve user files. Work only on the authorized phase/step; do not infer requirements or board mappings; keep provisional decisions labeled. Do not install software, alter global settings, commit, push, flash, or proceed to another phase without approval. Use real test results only and update progress/handoff/verification after authorized implementation.
