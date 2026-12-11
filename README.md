# DeskSense

**DeskSense: An IoT-Based Study Workspace Condition Monitoring and Control System Using STM32F407 and FreeRTOS**

> **Development status: UNDER DEVELOPMENT.** This repository currently contains project planning and traceability documentation only. Firmware, hardware integration, backend services, dashboards, and physical verification have not been implemented or demonstrated.

## Project overview

DeskSense is a proposed study-workspace monitoring and control system for BCA182 Embedded Systems Programming, Project 2. The intended platform is the RT-Spark Spark-1 development board based on STM32F407ZGT6. The project brief calls for onboard environmental and motion sensing, local and remote control, MQTT communication, time-series storage, and monitoring.

## Application problem

Study-space conditions and device state can be difficult to observe over time or adjust consistently. DeskSense will make temperature, humidity, illumination, proximity, movement, and output state visible locally and remotely, with persistent history and controlled operation.

## Proposed solution

The proposed system will acquire data from the board's fitted sensors, process it in concurrent FreeRTOS tasks, and communicate telemetry and validated control requests over onboard Wi-Fi and MQTT. A backend is planned to persist time-series data in InfluxDB, with Grafana for current and historical visualization. Local inputs and remote commands will share an explicitly documented control-priority policy, and acknowledgments will report actual output state.

This is a design intention, not a claim that any component is implemented or verified. Board wiring, pin assignments, interfaces, startup policy, and arbitration details remain provisional until confirmed from official board documentation and the assignment.

## Required platform and planned tools

- RT-Spark Spark-1 development board, STM32F407ZGT6.
- VS Code and PlatformIO.
- STM32Cube HAL/LL; FreeRTOS with a correctly configured portable layer.
- No Arduino framework.
- Onboard Wi-Fi, MQTT, InfluxDB, and Grafana are required by the supplied project brief.
- VS Code 1.150.0, Python 3.14.0, and PlatformIO Core 6.2.0 are available in the inspected environment. Target compatibility is not verified, and no dependency was installed for this task. See [PROGRESS.md](documentation/PROGRESS.md) and [SOURCES.md](documentation/SOURCES.md).

## High-level architecture

The intended data path is onboard sensors → STM32 acquisition and processing → MQTT → ingestion service → InfluxDB → Grafana. Control requests flow from a local input or remote MQTT client through validation and arbitration to an output, with an acknowledgment based on the output's actual state. The proposed architecture is documented in [ARCHITECTURE.md](documentation/ARCHITECTURE.md); all unverified decisions are marked provisional.

## Current development status

Phase 0 repository creation is confirmed. Phase 1, Step 1.2B requirements reconciliation is complete against the architect-reviewed page-by-page assignment summary. The original PDF is not required or stored in this repository. No firmware or hardware work has started.

## Documentation

- [Project requirements and traceability](documentation/PROJECT_REQUIREMENTS.md)
- [Development roadmap and phase gates](documentation/ROADMAP.md)
- [Proposed architecture](documentation/ARCHITECTURE.md)
- [Hardware inventory and uncertainties](documentation/HARDWARE_INVENTORY.md)
- [Master progress checklist](documentation/PROGRESS.md)
- [Persistent project handoff](documentation/PROJECT_HANDOFF.md)
- [Sources and dependency acknowledgments](documentation/SOURCES.md)
- [Verification matrix](verification/VERIFICATION.md)
- [Persistent Copilot instructions](.github/copilot-instructions.md)

## Pending setup and verification

1. Obtain official board and fitted-component documentation for the exact board revision.
2. Confirm the local VS Code/PlatformIO setup and supported board target before creating any project configuration.
3. Approve the project design and then authorize the next phase/step. Do not flash hardware, install dependencies, commit, push, or proceed automatically.
4. Collect real test results and evidence only after the relevant hardware/software tests are performed.
