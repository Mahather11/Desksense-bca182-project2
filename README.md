# DeskSense

**DeskSense: An IoT-Based Study Workspace Condition Monitoring and Control System Using STM32F407 and FreeRTOS**

> **Phase 1 diagnostic foundation complete. Phase 2 environmental measurement milestone passed.** The isolated RT-Spark diagnostic acquired temperature and humidity across a manual reset and a continuous 121.896-second measurement segment. Integrated environmental and optical acquisition passed the Step 2.6E.3A hardware checkpoint. Step 2.6E.3B verified contention on a separate mutex. Concurrent physical I2C2 timing and the remaining Phase 2 peripherals are pending.

## Project overview

DeskSense is a proposed study-workspace monitoring and control system for BCA182 Embedded Systems Programming, Project 2. The intended platform is the RT-Spark Spark-1 development board based on STM32F407ZGT6. The project brief calls for onboard environmental and motion sensing, local and remote control, MQTT communication, time-series storage, and monitoring.

## Application problem

Study-space conditions and device state can be difficult to observe over time or adjust consistently. DeskSense will make temperature, humidity, illumination, proximity, movement, and output state visible locally and remotely, with persistent history and controlled operation.

## Proposed solution

The proposed system will acquire data from the board's fitted sensors, process it in concurrent FreeRTOS tasks, and communicate telemetry and validated control requests over onboard Wi-Fi and MQTT. A backend is planned to persist time-series data in InfluxDB, with Grafana for current and historical visualization. Local inputs and remote commands will share an explicitly documented control-priority policy, and acknowledgments will report actual output state.

The end-to-end sensing, communications, backend, and dashboard system remains a design intention. The STM32Cube/FreeRTOS diagnostic bootstrap has been run on the board according to user-provided evidence; no application-level sensing or communications behavior is claimed. Architect-reviewed user photographs identify the physical PCB as RT-Spark Spark-1 HW: V1.1. The exact MCU and U8 markings remain unreadable; most wiring and peripheral behavior still require confirmation. The agent did not personally inspect the photographs.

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

Step 2.6E.4 integrates the ICM20608 motion task into the production firmware using the shared I2C2 mutex and typed motion snapshots. All 2,671 host assertions and ten builds passed. The isolated contention profile retains its verified behavior. Concurrent physical acquisition and the 100 ms motion deadline remain target checks. [Motion integration evidence](verification/evidence/phase2-step2.6e4-motion-task-build.txt)

Step 2.6E.3B verified real FreeRTOS handoff, timeout and priority inheritance in ten repetitions on a separate test mutex while environmental and optical acquisition continued. All 200 trace events were present. The capture reached 63 seconds of the planned 65 and included 16 post-verdict health records. Functional verification passed, with the duration deviation pending owner disposition. [Hardware report](verification/PHASE2_STEP2.6E3B_HARDWARE_REPORT.md)

Step 2.6E.3A passed the integrated hardware checkpoint. The owner’s verified ST-LINK upload and reset capture show 119 consecutive health records over 118 seconds. Environmental and optical readings were valid in the counted records with no reported faults, sensor communication errors or deadline misses. The next target checkpoint is mutex contention and priority inheritance using the software-verified diagnostic profile. [Hardware report](verification/PHASE2_STEP2.6E3A_HARDWARE_REPORT.md)

Step 2.6E.3 added the integrated AP3216C task with bounded I2C2 ownership and independent ALS, proximity and IR validity. All 2,505 host checks and nine builds passed. Integrated hardware response and continuity subsequently passed Step 2.6E.3A. Target mutex contention and priority inheritance remain pending. [Step 2.6E.3 verification evidence](verification/evidence/phase2-step2.6e3-optical-task-build.txt)

Step 2.6E.2 added the integrated environmental acquisition task on the independent PE0/PE1 software I2C bus. The candidate AHT driver publishes valid or invalid readings through the typed snapshot queue. All 2,444 host checks and nine builds passed. Integrated target operation remains unverified. [Step 2.6E.2 verification evidence](verification/evidence/phase2-step2.6e2-environmental-task-build.txt)


Step 2.6D added typed environmental, optical and motion snapshots and three latest-value queues. Freshness is checked at read time, optical channels retain separate last-success ticks, and per-consumer motion cursors acknowledge only successful reports. The integrated image retains its foundation health task. All 2,126 host assertions and nine builds passed, including a clean integrated build at 33,424 bytes SRAM and 13,336 bytes flash. [Snapshot design](documentation/INTEGRATED_FIRMWARE_DESIGN.md#step-26d-typed-snapshots-and-ipc) · [Step 2.6D build and host evidence](verification/evidence/phase2-step2.6d-snapshot-ipc-build.txt)


Step 2.5C/2.5E verified isolated IMU acquisition and bench motion response. The coldboot image was programmed and verified. Three hardware cold captures contain 183 summaries and 1,812 valid samples with six complete boot-record dumps. The project owner has approved the buffered-evidence amendment for project-level acceptance; no instructor approval artifact is evidenced. Live UART capture remains the published alternative. Formal closure is CLOSED for the isolated implementation scope and PENDING only any instructor-controlled rubric confirmation. Physical automatic bus clear remains INCONCLUSIVE. Step 2.6C established shared-I2C2 synchronization for the later integrated sensor tasks. [Final report](verification/PHASE2_STEP2.5_FINAL_REPORT.md)

Step 2.4C verified isolated AP3216C candidate acquisition. The operator confirmed repeated light and proximity changes and manual reset recovery. The post-reset capture yielded 130 valid ALS, PS and IR records over 129.129 seconds. Lux remains provisional. [Step 2.4C final report](verification/PHASE2_STEP2.4_FINAL_REPORT.md)

Step 2.3 passed physical I2C2 address verification. The operator’s post-reset capture shows ACKs on the first attempt at 0x1E, 0x68 and 0x10. All four firmware builds and 200 host checks passed during closure. Peripheral measurements and integrated acquisition remain pending. [Step 2.3C final report](verification/PHASE2_STEP2.3_FINAL_REPORT.md)

Phase 1 is complete for its defined diagnostic-foundation scope. The new Step 1.9A capture contains one startup banner followed by 120 consecutive records at one-second intervals, ending at `rtTick=120000`; the prior capture remains preserved and its counts are historical. The `desksense_hw11` build and 13 host formatter/tick checks pass. Broader assignment requirements remain open: exact MCU marking, physical U8 identity and calibrated accuracy, independent clock accuracy, measured LED timing, other sensor/application behavior, and later full-system testing. Step 2.1C is complete for its defined address-probe scope. Step 2.2C passed for physical acquisition in the reported ready state. [Hardware verification report](verification/PHASE2_STEP2.2_FINAL_REPORT.md)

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
- [Coldboot diagnostic design](documentation/COLDBOOT_DIAGNOSTIC_DESIGN.md)
- [Development environment audit](documentation/DEVELOPMENT_ENVIRONMENT.md)
- [Step 2.6B integrated firmware design](documentation/INTEGRATED_FIRMWARE_DESIGN.md)
- [Step 2.6C I2C2 mutex implementation evidence](verification/evidence/phase2-step2.6c-i2c2-mutex-build.txt)
- [Step 1.8 LED/UART hardware test procedure and evidence](verification/PHASE1_STEP1.8_HARDWARE_TEST.md)
- [Phase 1 final review](verification/PHASE1_FINAL_REPORT.md)
- [Persistent Copilot instructions](.github/copilot-instructions.md)

## Pending setup and verification

1. The architect-reviewed user photographs report PCB marking HW: V1.1, but the MCU package marking is unreadable. The recovered Step 2.1 upload transcript records successful ST-LINK programming and verification; the older Phase 1 upload transcript remains unavailable.
2. Full-system 30-minute reliability belongs to Phase 6 and is not a blocker to diagnostic-foundation closure.
3. Step 2.2C verified physical readings. A readable U8 marking or authoritative part record is still needed to resolve the AHT10/AHT21 discrepancy.
4. The Step 2.1C capture reports one address ACK at 0x38. This does not identify U8; the new diagnostic still reports MODEL=UNCONFIRMED.



## Phase 2 Step 2.1 status

The software I2C protocol core and isolated address-only probe have been implemented and software-validated. Host mocks pass 48 software I2C checks plus the original 13 diagnostic checks; the desksense_hw11 diagnostic build remains unchanged and the separate desksense_step2_probe environment builds for the STM32F407ZGT6 target. The user-provided serial capture reports `I2C_INIT=OK`, `I2C_IDLE=OK`, and a single address-level ACK on the configured PE0/PE1 bus; no sensor command, measurement, or model identification is claimed. The recovered original upload transcript and serial probe capture satisfy the evidence requirements for Step 2.1C closure. U8 identity remains unresolved: assignment AHT10 versus schematic AHT21, both documented at 0x38. See [sensor design](documentation/ENVIRONMENTAL_SENSOR_DESIGN.md), [hardware procedure](verification/PHASE2_STEP2.1_HARDWARE_TEST.md), and [evidence](verification/evidence/phase2-step2.1-soft-i2c-build.txt).



- [Environmental sensor identity and software I2C design](documentation/ENVIRONMENTAL_SENSOR_DESIGN.md)
- [Phase 2 Step 2.1 hardware test procedure](verification/PHASE2_STEP2.1_HARDWARE_TEST.md)
- [Phase 2 Step 2.1 final report](verification/PHASE2_STEP2.1_FINAL_REPORT.md)
- [Phase 2 Step 2.2 hardware test procedure](verification/PHASE2_STEP2.2_HARDWARE_TEST.md)
- [Phase 2 Step 2.2 build/test evidence](verification/evidence/phase2-step2.2-environmental-driver-build.txt)

- [Environmental sensor protocol comparison and candidate driver limits](documentation/ENVIRONMENTAL_SENSOR_DESIGN.md)