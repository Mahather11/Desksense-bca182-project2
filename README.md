# DeskSense

**DeskSense: An IoT-Based Study Workspace Condition Monitoring and Control System Using STM32F407 and FreeRTOS**

> **Development status: UNDER DEVELOPMENT.** Phase 1 Step 1.7 adds compile-verified active-low LED and USART1 diagnostics to the STM32Cube/FreeRTOS bootstrap. No board upload or physical runtime verification has occurred. Sensor drivers, Wi-Fi/MQTT, backend services, and dashboards remain unimplemented.

## Project overview

DeskSense is a proposed study-workspace monitoring and control system for BCA182 Embedded Systems Programming, Project 2. The intended platform is the RT-Spark Spark-1 development board based on STM32F407ZGT6. The project brief calls for onboard environmental and motion sensing, local and remote control, MQTT communication, time-series storage, and monitoring.

## Application problem

Study-space conditions and device state can be difficult to observe over time or adjust consistently. DeskSense will make temperature, humidity, illumination, proximity, movement, and output state visible locally and remotely, with persistent history and controlled operation.

## Proposed solution

The proposed system will acquire data from the board's fitted sensors, process it in concurrent FreeRTOS tasks, and communicate telemetry and validated control requests over onboard Wi-Fi and MQTT. A backend is planned to persist time-series data in InfluxDB, with Grafana for current and historical visualization. Local inputs and remote commands will share an explicitly documented control-priority policy, and acknowledgments will report actual output state.

The end-to-end sensing, communications, backend, and dashboard system remains a design intention. The compile-only STM32Cube and FreeRTOS bootstrap is implemented in software but has not been run on a board. Schematic revision HW1.1 mappings are documented from the architect-reviewed reference; board wiring and pin behavior still require physical confirmation.

## Required platform and planned tools

- RT-Spark Spark-1 development board, STM32F407ZGT6.
- VS Code and PlatformIO.
- STM32Cube HAL/LL; FreeRTOS with a correctly configured portable layer.
- No Arduino framework.
- Onboard Wi-Fi, MQTT, InfluxDB, and Grafana are required by the supplied project brief.
- VS Code 1.150.0, Python 3.14.0, and PlatformIO Core 6.2.0 are available. The desksense_hw11 STM32Cube/FreeRTOS configuration and Step 1.7 LED/UART diagnostics build for the STM32F407ZGT6 target manifest; hardware execution remains unverified. See DEVELOPMENT_ENVIRONMENT.md and SOURCES.md.

## High-level architecture

The intended data path is onboard sensors → STM32 acquisition and processing → MQTT → ingestion service → InfluxDB → Grafana. Control requests flow from a local input or remote MQTT client through validation and arbitration to an output, with an acknowledgment based on the output's actual state. The proposed architecture is documented in [ARCHITECTURE.md](documentation/ARCHITECTURE.md); all unverified decisions are marked provisional.

## Current development status

Phase 0 repository creation, Step 1.2B requirements reconciliation, Step 1.3 schematic mapping, Step 1.4 environment verification, Step 1.5 STM32Cube foundation, Step 1.6 FreeRTOS bootstrap, and Step 1.7 compile-only LED/UART diagnostics are complete in software. COM5 virtual COM enumeration is verified; SWD communication, scheduler execution, UART output, and LED behavior remain unverified. No board upload, reset, or flash occurred.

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
- [Step 1.8 LED/UART hardware test procedure](verification/PHASE1_STEP1.8_HARDWARE_TEST.md)
- [Persistent Copilot instructions](.github/copilot-instructions.md)

## Pending setup and verification

1. Review the Step 1.7 compile evidence and Step 1.8 hardware procedure; hardware validation requires separate authorization.
2. Identify the physical board revision and confirm fitted components and pin mappings.
3. Resolve the AHT10/AHT21 discrepancy and RW007 firmware/boot/protocol uncertainties.
4. Continue later implementation phases only after explicit authorization.
