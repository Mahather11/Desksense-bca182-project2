# Project requirements and traceability

## Source of truth

The current requirements baseline is the architect-reviewed, page-by-page summary supplied for this reconciliation task. The original assignment PDF is not in the repository and will not be added or downloaded. This document does not claim that an AI agent personally inspected the PDF.

- **Primary source:** Official architect-reviewed summary of `BCA182 - Project 2.pdf`, pages 1–8.
- **Assignment title:** Logging, Monitoring, and Controlling Using the STM32F407-based Development Board.
- **Assignment value:** 100 points.
- **Course:** BCA182 Embedded Systems Programming, Project 2.

## Status definitions

- **Mandatory:** Required by the assignment; absence prevents the core submission from meeting the rubric.
- **Conditional:** Required in a specified case or when the associated feature/fitted module exists.
- **Recommended:** Expressly suggested or preferred by the assignment, but not stated as an absolute requirement.
- **Proposed:** A DeskSense engineering choice, not an instructor requirement.
- **NOT TESTED:** The item has no accepted implementation or observed hardware evidence yet.

## Requirements register

**Seven schematic-related constraints:** REQ-91 through REQ-97 are derived engineering constraints from HW1.1 or the DeskSense reconciliation. They are traceability and implementation constraints, not additional wording or point categories in the official assignment rubric. Their classification is still controlled by the existing mandatory/conditional definitions.

| ID | PDF page | Requirement | Classification | Phase | Acceptance criterion | Verification |
|---|---|---|---|---|---|---|
| REQ-01 | 1 | Use the actual RT-Spark Spark-1 STM32F407ZGT6 development board. | Mandatory | 1–2 | Exact board revision and MCU identity are confirmed from board/manufacturer evidence. | NOT TESTED |
| REQ-02 | 1 | Implement an original, technically justified application scenario with meaningful operating conditions. | Mandatory | 1, 7 | DeskSense study-workspace scenario and rationale are traceable to measured signals and useful control behavior. | NOT TESTED |
| REQ-03 | 1 | Log sensor-generated measurements in a time-series database. | Mandatory | 4 | Real timestamped measurements from the STM32 are persistently queryable from InfluxDB. | NOT TESTED |
| REQ-04 | 1 | Monitor current and historical measurements through a usable dashboard. | Mandatory | 5 | Grafana shows current and historical sensor-originated data. | NOT TESTED |
| REQ-05 | 1 | Remotely control at least one fitted onboard output using MQTT. | Mandatory | 3, 5 | At least two distinct authorized MQTT commands change an observed onboard output. | NOT TESTED |
| REQ-06 | 2 | A computer and suitable programming interface must be used. | Mandatory | 1, 6 | Documented VS Code/PlatformIO build and actual board upload/interface are repeatable. | NOT TESTED |
| REQ-07 | 2 | A functioning network connection is required. | Mandatory | 3, 6 | Wi-Fi and broker connectivity are demonstrated and recover after temporary loss. | NOT TESTED |
| REQ-08 | 2 | Use VS Code. | Mandatory | 1, 2 | Build/edit workflow is documented for VS Code. | NOT TESTED |
| REQ-09 | 2 | Use PlatformIO. | Mandatory | 1–2 | Firmware builds and uploads through PlatformIO. | NOT TESTED |
| REQ-10 | 2 | Use the ST STM32 platform. | Mandatory | 1–2 | Exact ST/STM32 platform and board target are recorded and used. | NOT TESTED |
| REQ-11 | 2 | Use STM32Cube HAL/LL. | Mandatory | 2 | Authorized firmware builds with STM32Cube HAL/LL and no Arduino framework. | NOT TESTED |
| REQ-12 | 2 | Use a correctly configured FreeRTOS kernel and portable layer. | Mandatory | 2 | Matching kernel/portable layer/configuration execute on the target. | NOT TESTED |
| REQ-13 | 2 | Use an MQTT broker. | Mandatory | 3 | Telemetry, status, commands, and acknowledgments pass through the broker. | NOT TESTED |
| REQ-14 | 2 | Use InfluxDB for time-series persistence. | Mandatory | 4 | Device-originated telemetry is persisted with timestamps and queryable fields. | NOT TESTED |
| REQ-15 | 2 | Use Grafana for monitoring. | Mandatory | 5 | Required current and historical panels are available. | NOT TESTED |
| REQ-16 | 2 | Maintain a GitHub repository. | Mandatory | 0, 7 | Repository contains source, configuration, instructions, and evidence without credentials/generated clutter. | NOT TESTED |
| REQ-17 | 2 | Do not use an Arduino-based firmware framework. | Mandatory | 1–2 | PlatformIO configuration uses `framework = stm32cube` and no Arduino framework dependency. | NOT TESTED |
| REQ-18 | 2 | External sensors and actuators are optional and cannot replace required onboard sensors. | Mandatory | 2 | Required onboard sensors remain present and demonstrated even if optional hardware is added. | NOT TESTED |
| REQ-19 | 2 | Verify board revision, MCU, pin assignments, power requirements, and communication buses before selecting drivers. | Mandatory | 1–2 | Board-source evidence is recorded and every pin/power/bus assumption is supported. | NOT TESTED |
| REQ-20 | 3 | Prepare a complete inventory of every fitted onboard sensor, input, indicator, communication interface, and storage resource. | Mandatory | 1–2 | Every fitted item is inventoried with interface, pin mapping, use, evidence, and limitations. | NOT TESTED |
| REQ-21 | 3 | Read and demonstrate every fitted onboard sensor. | Mandatory | 2 | Each fitted sensor has a repeatable controlled test and real evidence. | NOT TESTED |
| REQ-22 | 3 | Integrate AHT10 temperature and humidity with valid changing readings, units, and timestamps. | Mandatory | 2, 4, 5 | Controlled changes produce valid readings in the required units and timestamped persistence. | NOT TESTED |
| REQ-23 | 3 | Integrate AP3216C light and proximity with repeatable illumination and nearby-object changes. | Mandatory | 2, 4, 5 | Both channels show repeatable real changes under controlled tests. | NOT TESTED |
| REQ-24 | 3 | Integrate ICM20608 accelerometer and gyroscope axes with a meaningful derived motion or orientation event. | Mandatory | 2, 4, 5 | Axes and derived event are demonstrated under stationary and controlled motion tests. | NOT TESTED |
| REQ-25 | 3 | Use fitted pushbuttons for local input and fitted indicators for safe control and observable feedback. | Mandatory | 2–3 | Local input and output feedback operate without unsafe state or undocumented priority. | NOT TESTED |
| REQ-26 | 3 | Inventory and integrate relevant fitted modules when technically applicable: LCD, LED matrix, RGB/individual LEDs, buzzer, IR receiver, RTC, SPI Flash, and microSD. | Conditional | 2–3 | Fitted relevant modules are inventoried and integrated or exclusions are technically justified. | NOT TESTED |
| REQ-27 | 3 | Do not label auxiliary modules unconditionally mandatory; justify every exclusion with evidence. | Mandatory | 1–2 | Inventory records fitted/unfitted status and an evidence-backed rationale for each excluded auxiliary module. | NOT TESTED |
| REQ-28 | 3 | Firmware must build, upload, and execute on the actual assigned board through PlatformIO. | Mandatory | 2, 6 | A real board build/upload/run is demonstrated for the exact assigned board. | NOT TESTED |
| REQ-29 | 3 | PlatformIO configuration must use `framework = stm32cube`. | Mandatory | 1–2 | Reproducible PlatformIO configuration contains the required STM32Cube framework setting. | NOT TESTED |
| REQ-30 | 3 | Include the FreeRTOS kernel, correct portable layer, and `FreeRTOSConfig.h`. | Mandatory | 2 | Build and runtime use the documented kernel/port/configuration. | NOT TESTED |
| REQ-31 | 3 | Verify MCU configuration, board manifest, clocks, memory, linker/startup files, I/O mappings, and upload/debug configuration. | Mandatory | 1–2 | Configuration evidence is recorded before/with each board bring-up. | NOT TESTED |
| REQ-32 | 3 | If no exact PlatformIO board definition exists, provide a validated custom board configuration. | Conditional | 1–2 | Custom manifest/configuration is built and upload-tested if required. | NOT TESTED |
| REQ-33 | 4 | Firmware responsibilities cover sensor acquisition, network communication, local control/feedback, and safe inter-task transfer/synchronization. | Mandatory | 2–3 | Demonstrations show all responsibilities with safe communication between tasks. | NOT TESTED |
| REQ-34 | 4 | Use appropriate FreeRTOS queues, semaphores, mutexes, event groups, or task notifications. | Mandatory | 2 | Selected synchronization primitive(s) are documented and observed to prevent unsafe sharing. | NOT TESTED |
| REQ-35 | 4 | Document task priorities, stack allocations, shared resources, actual scheduling periods, and synchronization decisions. | Mandatory | 2–6 | Laboratory report and firmware documentation match measured/configured runtime behavior. | NOT TESTED |
| REQ-36 | 4 | Prefer periodic FreeRTOS timing with mechanisms such as `vTaskDelayUntil` rather than busy waiting. | Recommended | 2 | Periodic tasks use RTOS delay mechanisms and no avoidable busy-wait loops. | NOT TESTED |
| REQ-37 | 4 | Check initialization and sensor read errors. | Mandatory | 2, 6 | Errors are reported safely and do not corrupt telemetry or block unrelated tasks. | NOT TESTED |
| REQ-38 | 4 | Network faults must not permanently block sensing or unrelated tasks. | Mandatory | 3, 6 | Disconnect test leaves feasible sensing/local control responsive. | NOT TESTED |
| REQ-39 | 4 | Implement Wi-Fi and MQTT reconnection. | Mandatory | 3, 6 | Recovery occurs without reflashing after temporary broker/network loss. | NOT TESTED |
| REQ-40 | 4 | Reject or safely ignore invalid and unauthorized MQTT commands. | Mandatory | 3, 6 | Malformed/unauthorized requests produce no unintended output change. | NOT TESTED |
| REQ-41 | 4 | Include serial diagnostics and a defined startup/default output state. | Mandatory | 2–3 | Startup state is safe/documented and serial diagnostics expose initialization/status. | NOT TESTED |
| REQ-42 | 4 | MQTT must support telemetry. | Mandatory | 3 | Real device samples are published using a documented structured payload. | NOT TESTED |
| REQ-43 | 4 | MQTT must support device status. | Mandatory | 3 | Connectivity, health, and reset/error state are observable. | NOT TESTED |
| REQ-44 | 4 | MQTT must support subscribed remote commands and command acknowledgments. | Mandatory | 3 | Valid commands are received and explicit positive/negative acknowledgments are published. | NOT TESTED |
| REQ-45 | 4 | MQTT identifiers and payload format must be unique and consistent. | Mandatory | 3 | Device/topic identifiers are unique and a structured JSON payload is documented. | NOT TESTED |
| REQ-46 | 4 | MQTT acknowledgments must report actual output state. | Mandatory | 3, 6 | State is verified/observed and acknowledgment reflects actual applied state. | NOT TESTED |
| REQ-47 | 4 | MQTT must use appropriate authentication and authorization. | Mandatory | 3 | Protected broker access and authorized command identity are demonstrated without publishing secrets. | NOT TESTED |
| REQ-48 | 5 | Log real, timestamped sensor measurements in InfluxDB. | Mandatory | 4 | Stored measurements originate from the board and have reliable timestamps. | NOT TESTED |
| REQ-49 | 5 | Ingestion service validates MQTT payloads and assigns reliable timestamps. | Mandatory | 4 | Invalid payloads are rejected and valid data receives documented timestamps. | NOT TESTED |
| REQ-50 | 5 | Ingestion service maintains consistent measurements, fields, units, and tags and documents startup/failure handling. | Mandatory | 4, 7 | Schema and startup/recovery instructions are complete and tested. | NOT TESTED |
| REQ-51 | 5 | Grafana must show temperature and humidity over time. | Mandatory | 5 | Unit-labelled historical temperature/humidity panels show real data. | NOT TESTED |
| REQ-52 | 5 | Grafana must show light and proximity over time. | Mandatory | 5 | Unit-labelled historical light/proximity panels show real data. | NOT TESTED |
| REQ-53 | 5 | Grafana must show movement/orientation metrics and meaningful detected events. | Mandatory | 5 | Historical panel/indicator represents real inertial data and derived events. | NOT TESTED |
| REQ-54 | 5 | Grafana must show current device connectivity and last received data time. | Mandatory | 5 | Dashboard discloses live/stale/disconnected state and last update. | NOT TESTED |
| REQ-55 | 5 | Grafana must show commanded versus actual output state. | Mandatory | 5 | Separate commanded and measured/applied states are displayed when available. | NOT TESTED |
| REQ-56 | 5 | Grafana must provide selectable historical time ranges. | Mandatory | 5 | User can select and apply at least two meaningful ranges. | NOT TESTED |
| REQ-57 | 5 | Grafana must provide at least one meaningful threshold, event indicator, or alert. | Mandatory | 5 | Threshold/event behavior responds to real persisted or current data. | NOT TESTED |
| REQ-58 | 5 | Grafana titles, units, legends, and time axes must be readable. | Mandatory | 5 | Dashboard is usable and all displayed values are correctly labelled. | NOT TESTED |
| REQ-59 | 5 | Report each measured signal, sampling interval, timestamp source, and corresponding InfluxDB field. | Mandatory | 7 | Laboratory report and data schema contain traceable signal metadata. | NOT TESTED |
| REQ-60 | 5 | An authorized user must issue at least two distinct MQTT commands to a fitted onboard output. | Mandatory | 3, 5 | Two commands are demonstrated with authorization and observable output changes. | NOT TESTED |
| REQ-61 | 5 | Demonstrate a valid remote command, observable onboard output change, actual-result acknowledgment, and local input according to documented priority. | Mandatory | 3, 6 | End-to-end control tests pass under both remote and local input conditions. | NOT TESTED |
| REQ-62 | 5 | Prepare a verification matrix before final demonstration, including condition, expected behavior, observed behavior, and pass/fail. | Mandatory | 6 | Matrix is complete and used to record evidence before/during the demonstration. | NOT TESTED |
| REQ-63 | 6 | Perform controlled changes for AHT10, AP3216C, and ICM20608. | Mandatory | 6 | Repeatable environmental, illumination/object, and motion tests have observed evidence. | NOT TESTED |
| REQ-64 | 6 | Test relevant fitted input/output and feedback modules. | Mandatory | 6 | Fitted relevant modules pass targeted tests or have documented evidence-backed exclusions. | NOT TESTED |
| REQ-65 | 6 | Test concurrent FreeRTOS sensing, communication, and control. | Mandatory | 6 | Integrated test demonstrates concurrent responsibilities and no permanent blocking. | NOT TESTED |
| REQ-66 | 6 | Test task timing and inter-task synchronization. | Mandatory | 6 | Priority/stack/period/synchronization behavior is observed and recorded. | NOT TESTED |
| REQ-67 | 6 | Demonstrate MQTT telemetry persisted in InfluxDB and displayed in Grafana. | Mandatory | 6 | End-to-end message comparison proves real sensor-originated telemetry. | NOT TESTED |
| REQ-68 | 6 | Test two valid remote commands and malformed-command rejection. | Mandatory | 6 | Both commands work; malformed input is rejected safely. | NOT TESTED |
| REQ-69 | 6 | Test actual-state acknowledgment. | Mandatory | 6 | Independent output observation agrees with acknowledgment. | NOT TESTED |
| REQ-70 | 6 | Test temporary network/broker disconnection, sensing responsiveness, and MQTT recovery without reflashing. | Mandatory | 6 | Defined recovery behavior and feasible sensing continuity are observed. | NOT TESTED |
| REQ-71 | 6 | Operate continuously for at least 30 minutes. | Mandatory | 6 | Timestamped run is at least 30 minutes with anomalies/gaps documented. | NOT TESTED |
| REQ-72 | 6 | Compare expected and received telemetry messages. | Mandatory | 6 | Payload counts/fields/timestamps/values are reconciled against actual observations. | NOT TESTED |
| REQ-73 | 6 | Report missing data, disconnections, resets, errors, and task-health state. | Mandatory | 6 | Test records and system status disclose all tested faults and recoveries. | NOT TESTED |
| REQ-74 | 6 | Conduct at least 10 command-response trials. | Mandatory | 6 | At least 10 valid trials are retained with method and raw timing data. | NOT TESTED |
| REQ-75 | 6 | Report minimum, median, and maximum command-response times. | Mandatory | 6 | All three metrics are calculated from at least 10 observed trials and units disclosed. | NOT TESTED |
| REQ-76 | 6 | Support all three core capabilities on the actual system. | Mandatory | 7 | Logging, monitoring, and control work end-to-end on the actual board. | NOT TESTED |
| REQ-77 | 7 | Acknowledge every external library, sample driver, and borrowed code source. | Mandatory | 1, 7 | Sources register identifies source, version/revision, license, use, and URL. | NOT TESTED |
| REQ-78 | 8 | Never publish Wi-Fi passwords, broker credentials, InfluxDB tokens, API keys, or secrets. | Mandatory | 1, 7 | Repository scan and runtime evidence confirm credentials are absent or ignored. | NOT TESTED |
| REQ-79 | 8 | Use protected local configuration and documented placeholders. | Mandatory | 1–7 | Tracked templates contain placeholders; real credentials remain in ignored local configuration. | NOT TESTED |
| REQ-80 | 2 | Use onboard sensors → STM32Cube/FreeRTOS → MQTT broker → ingestion service → InfluxDB → Grafana as the required data flow. | Mandatory | 1–5 | Architecture and implementation trace the full required data path. | NOT TESTED |
| REQ-81 | 2 | Use authorized control interface → MQTT broker → STM32 firmware → onboard output → acknowledgment as the required control flow. | Mandatory | 3, 5 | End-to-end control test demonstrates every control-flow stage. | NOT TESTED |
| REQ-82 | 2 | The MQTT broker is not the time-series database, and Grafana is not the required actuator-control transport. | Mandatory | 4–5 | InfluxDB persists telemetry and MQTT remains the command transport; no confusion of roles. | NOT TESTED |
| REQ-83 | 2 | Local or cloud deployment is acceptable where supported. | Conditional | 4–5 | Selected deployment is documented and reproducible. | NOT TESTED |
| REQ-84 | 4 | Environmental/proximity polling should start in the 1–5 second range, aggregated MQTT telemetry in 5–10 seconds, and motion polling faster where justified. | Recommended | 2–3 | Implemented periods are documented and deviations are justified. | NOT TESTED |
| REQ-85 | 5 | The external MQTT ingestion service may run on a computer or server. | Conditional | 4 | Approved deployment runs ingestion externally from STM32 and startup/failure procedures are documented. | NOT TESTED |
| REQ-86 | 5 | A direct InfluxDB client on the STM32 is not required. | Recommended exclusion | 4 | Architecture uses MQTT/ingestion rather than an unnecessary STM32 database client. | NOT TESTED |
| REQ-87 | 5 | MQTT control may use a desktop client, mobile client, or simple web interface; a custom React dashboard is not mandatory. | Conditional | 5 | A usable authorized control client is demonstrated or a comparable approved interface is used. | NOT TESTED |
| REQ-88 | 5 | A servo motor is not required. | Recommended exclusion | 2–3 | Required fitted onboard output is used; no servo dependency is introduced unless separately approved. | NOT TESTED |
| REQ-89 | 5 | Do not present fabricated or manually entered readings as actual device measurements. | Mandatory | 4–7 | Data provenance, source, timestamps, and evidence distinguish real readings from examples. | NOT TESTED |
| REQ-90 | 8 | Required low-level implementation dependencies include HAL/LL, FreeRTOS, PlatformIO, RT-Spark configuration, RTOS port, middleware, and adapted peripheral code. | Mandatory | 1–2 | Installed/selected dependencies and adaptations are source-licensed and board-compatible. | NOT TESTED |
| REQ-91 | 3–10 | Maintain schematic revision HW1.1 pin mapping and complete fitted-hardware inventory. | Mandatory | 1 | All schematic-derived mappings are source-paged and unknown mappings remain unverified. | NOT TESTED |
| REQ-92 | 4 | Preserve and document the AHT10/AHT21 discrepancy until physical identification confirms the fitted sensor. | Mandatory | 1–2 | No unsupported final AHT10/AHT21 driver selection occurs before physical confirmation. | NOT TESTED |
| REQ-93 | 8 | Identify the RW007 firmware and boot-selection/protocol behavior before Wi-Fi driver implementation. | Mandatory | 1–3 | RW007 firmware and transport details are evidenced or implementation remains blocked. | NOT TESTED |
| REQ-94 | 5, 8 | Protect shared SPI2 access between RW007 and W25Q128 with mutually exclusive chip selects and synchronized bus ownership. | Mandatory | 2–3 | Shared-bus test has no simultaneous CS/bus ownership and recovers cleanly. | NOT TESTED |
| REQ-95 | 4 | Protect I2C2 access among AP3216C, ICM20608-G, and ES8388. | Mandatory | 2 | Shared-bus access is serialized and timeout/recovery behavior is documented. | NOT TESTED |
| REQ-96 | 6 | Inventory and evaluate the ST7789V3 FSMC LCD, active control pins, backlight/reset/tearing signals. | Conditional | 2 | LCD mapping and integration/rejection evidence are complete and actual behavior is physically verified if integrated. | NOT TESTED |
| REQ-97 | 4, 7 | Inventory the ES8388 audio codec and onboard microphone/output circuitry rather than silently excluding it. | Conditional | 1–2 | Audio fitting and integration scope are physically confirmed or a justified exclusion is documented. | NOT TESTED |

## Conditional and proposed requirements

The table above already records relevant conditional cases:

- **REQ-26 and REQ-32:** apply when fitted modules or a missing exact PlatformIO board definition are present.
- **REQ-33 through REQ-47:** apply across mandatory firmware/MQTT implementation but one or more features are conditional on the fitted module or deployment.
- **REQ-61:** local control is mandatory and requires the selected control priority to be documented.

The following are proposed DeskSense decisions, not instructor mandates:

| Proposed decision | Status | Notes |
|---|---|---|
| Study workspace application | Proposed | Selected by the supplied project scenario. |
| Mosquitto broker | Proposed | Alternative MQTT brokers are acceptable. |
| Python ingestion service | Proposed | External ingestion may use another implementation. |
| Local InfluxDB deployment | Proposed | Local or cloud deployment is acceptable where supported. |
| Grafana-first monitoring interface | Proposed | Dashboard framework is unrestricted. |
| Separate authenticated MQTT control client | Proposed | MQTT desktop/mobile/simple web client is acceptable. |
| Onboard LED for initial remote control | Proposed; unverified | Fitted output and pin mapping must be confirmed. |
| Two-second environmental sampling | Proposed | Assignment suggests 1–5 seconds. |
| Five-second MQTT publishing interval | Proposed | Assignment suggests 5–10 seconds, but another justified interval is acceptable. |
| Faster motion sampling | Proposed | Requires justification and testing. |
| Local override and priority policy | Proposed | Priority rules must be designed and documented. |
| Modular C/C++ firmware | Proposed | Language/framework choices must remain within PlatformIO/STM32Cube/FreeRTOS rules. |
| Docker Compose | Proposed | Optional, only if it improves the approved deployment. |

## Complete 100-point grading rubric

| Rubric ID | Category | Points | Assessment |
|---|---|---:|---|
| R1 | System concept and architecture | 10 | Original/coherent application, accurate architecture, complete hardware inventory, traceable requirements. |
| R2 | Onboard peripheral integration | 20 | Correct sensing, fitted-module integration, inputs, outputs, feedback, and documented limitations. |
| R3 | STM32Cube/FreeRTOS firmware design | 20 | PlatformIO firmware, concurrent tasks, priorities, synchronization, modularity, error handling. |
| R4 | MQTT and remote control | 15 | Telemetry schema, subscribed commands, validation, acknowledgments, actual-state control. |
| R5 | InfluxDB and Grafana | 15 | Consistent timestamped storage, useful panels, units, ranges, and alerts. |
| R6 | Testing and reliability | 10 | Repeatable end-to-end testing, network recovery, sustained operation, response measurements. |
| R7 | Documentation and repository | 10 | PlatformIO configuration, build instructions, task design, verification evidence, meaningful commits, secure credentials. |
|  | **TOTAL** | **100** |  |

All three core capabilities—logging, monitoring, and controlling—must work on the actual system. A dashboard without sensor-originated data, simulated actuator control, or firmware using the wrong framework is incomplete.

## Five official submission deliverables

| ID | Deliverable | Required content |
|---|---|---|
| D1 | Working prototype | Actual RT-Spark board runs STM32Cube/FreeRTOS firmware and demonstrates required functions. |
| D2 | GitHub repository | PlatformIO configuration, custom board configuration if needed, STM32Cube/FreeRTOS configuration, firmware, ingestion service, README, test artifacts, meaningful commit history; no credentials/generated temporary files. |
| D3 | Laboratory report | Application problem, architecture, hardware inventory, FreeRTOS task design, synchronization, MQTT topics/payloads, InfluxDB schema, Grafana panels, local/remote control logic. |
| D4 | Photographs and screenshots | Actual board/modules, build/upload output, diagnostics, MQTT traffic, database records, Grafana, and command acknowledgments. |
| D5 | Verification matrix | Sensor/module tests, task operation, safe command handling, 30-minute continuity test, at least 10 latency trials, limitations, and justified exclusions. |
