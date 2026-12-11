# Proposed system architecture

**Status:** Design proposal only. The architect-reviewed eight-page assignment summary is reconciled, while official board documentation remains unavailable. Confirm all fitted parts, pin mappings, interfaces, and tool-compatible targets before implementation. No board pin assignments are proposed here.

## Design boundaries

- The RT-Spark Spark-1 STM32F407ZGT6 is the specified target in the supplied project brief.
- STM32Cube HAL/LL and a correctly configured FreeRTOS portable layer are intended; Arduino is excluded.
- Sensor and peripheral interfaces, onboard Wi-Fi details, broker, topic schema, task timing, output list, and backend service mechanism are **PROVISIONAL / UNVERIFIED**.
- The architecture is original project planning and does not reuse LabSentinel code, identifiers, dashboard layout, or documentation.

## Overall system architecture

```mermaid
flowchart LR
    subgraph Board["RT-Spark Spark-1 / STM32F407ZGT6 (specified target)"]
        Sensors["Fitted sensors\nAHT10 / AP3216C / ICM20608\nplus inventory-confirmed sensors"]
        IO["Verified local inputs and outputs\nbuttons / indicators / other fitted I/O"]
        Acquire["Sensor acquisition"]
        Process["Validation, units, derived motion event"]
        Bus["Inter-task queues / state"]
        Control["Command validation and arbitration"]
        Drivers["HAL/LL and verified peripheral drivers"]
        Wifi["Onboard Wi-Fi (interface UNVERIFIED)"]
        Sensors --> Drivers --> Acquire --> Process --> Bus
        IO --> Drivers
        Bus --> Control --> Drivers
        Bus --> Wifi
        Wifi --> Bus
    end
    Broker["MQTT broker\nlocation and configuration PROVISIONAL"]
    Ingest["Ingestion service\nimplementation PROVISIONAL"]
    DB["InfluxDB"]
    UI["Grafana\ncurrent and historical monitoring"]
    Remote["Remote MQTT client / control interface"]
    Wifi <-->|"Telemetry and commands"| Broker
    Broker <--> Ingest
    Ingest --> DB --> UI
    Remote <-->|"Commands and acknowledgments"| Broker
```

## Sensor acquisition data flow

```mermaid
flowchart LR
    Physical["Physical workspace conditions / motion"]
    Sensors["Board-fitted sensors\nidentity and interface confirmed from sources"]
    Drivers["Per-device HAL/LL access\nmapping UNVERIFIED"]
    Sample["Timestamped raw samples"]
    Check["Range, validity, and freshness checks"]
    Convert["Convert to documented units"]
    Motion["ICM20608-derived motion event\nalgorithm and thresholds PROVISIONAL"]
    Publish["Publish to shared telemetry queue/state"]
    Evidence["Real hardware verification record"]
    Physical --> Sensors --> Drivers --> Sample --> Check --> Convert --> Publish
    Sample --> Motion --> Publish
    Sensors --> Evidence
```

The planned sensor set includes AHT10 temperature/humidity, AP3216C light/proximity, ICM20608 acceleration/angular rate, and every additional sensor confirmed fitted to the board. Sampling intervals, calibration, units, filtering, and event thresholds require engineering decisions and tests; none are asserted as assignment values.

## FreeRTOS task responsibilities

Task boundaries are proposed, not final. Priorities, periods, stack sizes, timeouts, and interrupt behavior are **UNVERIFIED** and must be designed for the selected FreeRTOS port and measured on hardware.

| Proposed responsibility | Work | Coordination and failure behavior |
|---|---|---|
| Sensor acquisition | Read each confirmed sensor and timestamp samples. | Publish validated samples to a bounded queue; report read errors, avoid blocking unrelated control work. |
| Data processing | Validate freshness/ranges, convert units, derive motion events. | Send a coherent telemetry snapshot to communications and local-display consumers. |
| Communications | Maintain Wi-Fi/MQTT state, send telemetry, receive command messages. | Deliver parsed requests to command validation; reconnect with a bounded, currently provisional backoff policy. |
| Control and local input | Read debounced local inputs, validate remote requests, arbitrate, apply outputs. | Serialize output changes; return acknowledgment derived from actual state. |
| Health/status (optional) | Track task health, reset reason, connection state, and diagnostics. | Scope and implementation depend on resource budget and requirements. |

Use queues or other RTOS synchronization primitives selected after reviewing data ownership and timing. Never share mutable multi-field sensor/output state without a defined consistency mechanism. No task topology has yet been implemented.

## MQTT telemetry and control flow

```mermaid
sequenceDiagram
    participant S as Sensor / processing responsibility
    participant C as Device communications
    participant B as MQTT broker
    participant R as Remote client
    participant K as Device control/arbitration
    participant O as Physical output
    S->>C: Validated timestamped telemetry
    C->>B: Publish telemetry (topic/schema PROVISIONAL)
    B-->>R: Deliver telemetry
    R->>B: Control request (at least two commands required)
    B->>C: Deliver request
    C->>K: Parsed request
    K->>K: Validate command, authorization, payload, and priority
    alt Accepted
        K->>O: Apply requested action
        O-->>K: Read/confirm actual state where supported
        K-->>C: Result and actual state
        C->>B: Publish acknowledgment
        B-->>R: Deliver acknowledgment
    else Rejected
        K-->>C: Explicit rejection and reason
        C->>B: Publish negative acknowledgment
        B-->>R: Deliver rejection
    end
```

MQTT topics, message format, retained/QoS policy, authorization model, and precise command set are **PROVISIONAL**. A request acknowledgment must not report success merely because a request was received; it must distinguish validation, application, and actual output state.

## Ingestion service and InfluxDB flow

```mermaid
flowchart LR
    Device["STM32 MQTT telemetry"]
    Broker["MQTT broker"]
    Ingest["Ingestion service\nprotocol/schema validation"]
    Normalize["Timestamp and field normalization\nschema PROVISIONAL"]
    Write["InfluxDB write"]
    Query["InfluxDB query"]
    Grafana["Grafana panels"]
    Device --> Broker --> Ingest --> Normalize --> Write --> Query --> Grafana
```

The ingestion component and deployment topology are not selected. The service must not silently convert invalid messages into plausible readings. Credentials must remain outside source control; exact database/bucket/retention settings require approval and source-grounded design.

## Grafana monitoring

The planned interface will present current measurements and historical trends from InfluxDB and, if supported by the approved design, remote controls routed through MQTT. Dashboard organization, panel arrangement, colors, identifiers, and specific visual encodings have not been designed. Create an original layout after the data schema and assignment wording are confirmed. Confirm displayed values against stored records and report stale/disconnected states explicitly.

## Local and remote control arbitration

```mermaid
flowchart TD
    Local["Local input event"]
    Remote["Remote MQTT request"]
    Validate["Validate syntax, command, range, authorization"]
    Arbiter["Single control arbiter\npriority policy PROVISIONAL"]
    Apply["Apply output through verified driver"]
    State["Determine actual output state"]
    Ack["Acknowledge accepted/rejected result\nand actual state"]
    Local --> Arbiter
    Remote --> Validate
    Validate -->|valid| Arbiter
    Validate -->|invalid/unauthorized| Ack
    Arbiter --> Apply --> State --> Ack
```

The task brief requires a documented local-control priority but does not state its policy. A single serialized arbiter is a proposed way to avoid conflicting writers; priority, override duration, and behavior under offline/invalid input must be agreed and tested before implementation.

## Startup behavior

Proposed sequence, subject to board documentation and safe-output review:

1. Reset/startup and platform initialization using verified board support.
2. Place outputs into a documented safe state before enabling remote control.
3. Initialize the selected HAL/LL peripherals and create/start FreeRTOS tasks.
4. Independently validate sensor availability and expose explicit health/error state.
5. Start local sensing/control without requiring network availability.
6. Attempt Wi-Fi and MQTT connection; report connection status and begin telemetry when connected.
7. Accept remote commands only after the required validation/authorization path is ready.

This sequence is provisional. Required safe states, boot-time behavior, and watchdog/reset policy must be confirmed from requirements and hardware analysis.

## Network failure and recovery behavior

During loss of Wi-Fi, broker, or ingestion connectivity, the system should keep safe local sensing/control operating where possible, expose offline status, and avoid representing unsent telemetry as persisted. Reconnect attempts should use a bounded, reviewed policy; on recovery, restore MQTT subscriptions and resume telemetry without claiming delivery for missing samples. Buffering, retention limits, duplicate handling, time synchronization, and command expiry are **PROVISIONAL** design questions. Verify disconnection and recovery with real hardware.
