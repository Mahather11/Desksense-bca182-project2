# DeskSense

**DeskSense: An IoT-Based Study Workspace Condition Monitoring and Control System Using STM32F407 and FreeRTOS**

> **Development status: Phase 1 diagnostic foundation complete; project remains under development.** Step 1.9A validated a new user-provided boot-continuity capture with one startup banner and 120 consecutive one-second records through the 120-second runtime mark. The target build and 13 host checks pass. This closes only the diagnostic foundation; physical board markings, measured LED cadence, independent clock accuracy, sensors, Wi-Fi/MQTT, backend services, dashboards, and later full-system reliability remain unverified or unimplemented.

## Project overview

DeskSense is a proposed study-workspace monitoring and control system for BCA182 Embedded Systems Programming, Project 2. The intended platform is the RT-Spark Spark-1 development board based on STM32F407ZGT6. The project brief calls for onboard environmental and motion sensing, local and remote control, MQTT communication, time-series storage, and monitoring.

## Application problem

Study-space conditions and device state can be difficult to observe over time or adjust consistently. DeskSense will make temperature, humidity, illumination, proximity, movement, and output state visible locally and remotely, with persistent history and controlled operation.

## Proposed solution

The proposed system will acquire data from the board's fitted sensors, process it in concurrent FreeRTOS tasks, and communicate telemetry and validated control requests over onboard Wi-Fi and MQTT. A backend is planned to persist time-series data in InfluxDB, with Grafana for current and historical visualization. Local inputs and remote commands will share an explicitly documented control-priority policy, and acknowledgments will report actual output state.

The end-to-end sensing, communications, backend, and dashboard system remains a design intention. The STM32Cube/FreeRTOS diagnostic bootstrap has been run on the board according to user-provided evidence; no application-level sensing or communications behavior is claimed. Schematic revision HW1.1 mappings are documented from the architect-reviewed reference; exact physical board identity and most wiring/peripheral behavior still require confirmation.

## Required platform and planned tools

- RT-Spark Spark-1 development board, STM32F407ZGT6.
- VS Code and PlatformIO.
- STM32Cube HAL/LL; FreeRTOS with a correctly configured portable layer.
- No Arduino framework.
- Onboard Wi-Fi, MQTT, InfluxDB, and Grafana are required by the supplied project brief.
- VS Code 1.150.0, Python 3.14.0, and PlatformIO Core 6.2.0 are available. The desksense_hw11 STM32Cube/FreeRTOS configuration and Step 1.7 LED/UART diagnostics build for the STM32F407ZGT6 target manifest; limited diagnostic runtime evidence is available from user-provided captures. See DEVELOPMENT_ENVIRONMENT.md and SOURCES.md.

## High-level architecture

The intended data path is onboard sensors → STM32 acquisition and processing → MQTT → ingestion service → InfluxDB → Grafana. Control requests flow from a local input or remote MQTT client through validation and arbitration to an output, with an acknowledgment based on the output's actual state. The proposed architecture is documented in [ARCHITECTURE.md](documentation/ARCHITECTURE.md); all unverified decisions are marked provisional.

## Current development status

Phase 1 is complete for its defined diagnostic-foundation scope. The new Step 1.9A capture contains one startup banner followed by 120 consecutive records at one-second intervals, ending at `rtTick=120000`; the prior capture remains preserved and its counts are historical. The `desksense_hw11` build and 13 host formatter/tick checks pass. Broader assignment requirements remain open: physical board identity, independent clock accuracy, measured LED timing, sensor/application behavior, and later full-system testing. Phase 2 has not started.

## Documentation

- [Project requirements and traceability](documentation/PROJECT_REQUIREMENTS.md)
- [Development roadmap and phase gates](documentation/ROADMAP.md)
- [Proposed architecture](documentation/ARCHITECTURE.md)
- [FreeRTOS bootstrap design](documentation/FREERTOS_DESIGN.md)
- [Hardware inventory and uncertainties](documentation/HARDWARE_INVENTORY.md)
- [Authoritative schematic pin mapping](documentation/PIN_MAPPING.md)
- [Master progress checklist](documentation/PROGRESS.md)
- [Persistent project handoff](documentation/PROJECT_HANDOFF.md)
- [Sources and dependency acknowledgments](documentation/SOURCES.md)
- [Verification matrix](verification/VERIFICATION.md)
- [Development environment audit](documentation/DEVELOPMENT_ENVIRONMENT.md)
- [Step 1.8 LED/UART hardware test procedure and evidence](verification/PHASE1_STEP1.8_HARDWARE_TEST.md)
- [Phase 1 final review](verification/PHASE1_FINAL_REPORT.md)
- [Persistent Copilot instructions](.github/copilot-instructions.md)

## Pending setup and verification

1. Retain the limitations that the original upload transcript and physical board/MCU markings are unavailable; the banner reports the configured target only.
2. Full-system 30-minute reliability belongs to Phase 6 and is not a blocker to diagnostic-foundation closure.
3. The first Phase 2 sensor milestone is resolving U8 AHT10/AHT21 identity and compatibility before driver selection.
4. Phase 2 remains unstarted and requires separate authorization.
