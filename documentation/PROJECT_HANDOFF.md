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
- A custom desksense_hw11 PlatformIO manifest/configuration and compile-only STM32Cube/FreeRTOS bootstrap now exist. Schematic pin mapping remains documented but physically unverified.
- Schematic pin mappings are documented in `PIN_MAPPING.md`; no schematic mapping is physically verified.
- Open discrepancy: assignment requires AHT10, but schematic U8 is labeled AHT21.
- Open uncertainty: RW007 firmware, boot-selection sequence, and transport protocol are not established.

## Current implementation status

- Phase 0 repository creation is confirmed.
- Phase 1, Step 1.2B requirements reconciliation is complete.
- Phase 1, Step 1.3 schematic inventory and pin-mapping documentation is complete.
- Phase 1, Step 1.4 development-environment audit is complete.
- Step 1.5 created the STM32Cube project shell and successful ELF/BIN outputs.
- Step 1.6 added a compile-only FreeRTOS V10.3.1 GCC ARM_CM4F bootstrap with two periodic diagnostic tasks and fault hooks. Initial and clean builds succeeded.
- Step 1.7 added active-low PF12/PF11 LED diagnostics, USART1 PA9/PA10 polling diagnostics, a boot clock/version banner, wrap-safe tick and task counters, FreeRTOS heap and byte-converted stack high-water telemetry, and host tests for bounded formatter behavior. Initial and clean builds succeeded.
- Step 1.7 build verification is software-only and recorded as ENV-12 and `verification/evidence/phase1-step1.7-led-uart-build.txt`. The Step 1.8 hardware procedure is documented but NOT RUN.
- No sensor drivers, Wi-Fi/MQTT, backend, dashboards, or physical execution have been implemented or verified.
- No board was flashed or physically verified. Hardware procedures remain NOT TESTED; Step 1.6 and Step 1.7 build verification are software-only.

## Hardware and environment uncertainties

- Exact board revision and complete fitted component list are unverified.
- Interfaces, pin mappings, GPIO polarity, voltage/current limits, and module identities beyond task-brief names are unverified.
- Git is available (2.55.0.windows.5); Python is available (3.14.0); VS Code is available (1.150.0).
- PlatformIO Core 6.2.0 runs through python -m platformio; standalone pio and platformio commands are not on PATH. The desksense_hw11 target manifest compiles with ststm32 20.0.0, STM32CubeF4 1.28.3, and ARM GNU 1.70201.0. Runtime board compatibility remains unverified.
- Virtual COM5 enumeration is verified from user-provided `python -m platformio device list` output: USB VID:PID `0483:374B`, STMicroelectronics STLink Virtual COM Port. This does not prove SWD communication or board execution.
- No package was installed or upgraded for Steps 1.6-1.7; the project resolver uses the locally installed pinned framework package.
- Phase 1 Steps 1.4-1.7 software work is complete; build evidence remains compile-only.

## Known blockers

1. Official Spark-1/module documentation absent: cannot verify complete onboard inventory or any pin/interface mapping.
2. The custom PlatformIO target manifest compiles, but physical board and peripheral compatibility remain unverified.
3. Hardware runtime evidence is absent; the scheduler, clocks, stacks, and task periods have only compile/link evidence.
4. AHT10/AHT21 requires physical identification.
5. RW007 firmware/boot/protocol requires verification.
6. A project-owned HW1.1 target manifest is available; exact physical board revision is still unconfirmed.
7. COM5 is enumerated, but SWD communication remains unverified.

## Completed and pending work

**Completed:** Repository inspection; environment observation; full requirements reconciliation; rubric and D1-D5 deliverables; roadmap; hardware topology; schematic inventory; authoritative pin mapping; Step 1.5 foundation; Step 1.6 FreeRTOS bootstrap; Step 1.7 compile-only LED/UART diagnostics and formatter tests; Step 1.8 hardware procedure; progress/handoff; source register; verification matrix; persistent Copilot instructions; .gitignore.
PlatformIO 6.2.0, ststm32 20.0.0, STM32CubeF4 1.28.3, ARM GNU 1.70201.0, and OpenOCD 3.1200.7 were locally verified. No official RT-Spark PlatformIO manifest was found; the project-owned HW1.1 manifest compiles. No physical target was detected or tested.

**Pending:** Human review of Step 1.7 build evidence and Step 1.8 procedure; physical board/clock/scheduler/LED/UART validation when separately authorized; resolve AHT10/AHT21 and RW007; begin later phases only when explicitly authorized.

## Next recommended action

Review `verification/evidence/phase1-step1.7-led-uart-build.txt`, `documentation/FREERTOS_DESIGN.md`, and `verification/PHASE1_STEP1.8_HARDWARE_TEST.md`. Step 1.7 stops before hardware execution: no upload, erase, reset, flash, debugger probe, or serial device access occurred. Review and separately authorize Step 1.8 before running its commands.

## Instructions for future AI agents

Read this file plus `PROJECT_REQUIREMENTS.md`, `ROADMAP.md`, and `PROGRESS.md` before implementation. Inspect Git state and preserve user files. Work only on the authorized phase/step; do not infer requirements or board mappings; keep provisional decisions labeled. Do not install software, alter global settings, commit, push, flash, or proceed to another phase without approval. Use real test results only and update progress/handoff/verification after authorized implementation.
