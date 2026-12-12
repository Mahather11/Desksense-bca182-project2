# Proposed system architecture

**Status:** Original system architecture proposal. The Step 1.7 diagnostic image was later reported run on the board; Step 1.9 reviewed its saved USART capture and reproduced the build/tests. This evidence covers only two periodic diagnostic tasks, LEDs, and UART. Step 2.2C subsequently verified the isolated environmental sensor path. Integrated acquisition, networking and the end-to-end system remain pending.

## Design boundaries

- The RT-Spark Spark-1 STM32F407ZGT6 is the specified target in the supplied project brief.
- STM32Cube HAL/LL and the FreeRTOS V10.3.1 GCC ARM_CM4F port compile for the target. The Step 1.8 log shows diagnostic task and tick progress on hardware; broader scheduler stress and application-task runtime behavior remain unverified. Arduino is excluded.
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

Application task boundaries below remain proposed, not final. The current compile-only bootstrap is the limited exception: DiagnosticTask250ms and DiagnosticTask1000ms use vTaskDelayUntil() at priority 1, each with a configured 192-word stack. These tasks only increment debugger-visible counters; they do not read sensors, communicate, or drive hardware. Timing and stack high-water behavior remain **UNVERIFIED** until run on the board. See FREERTOS_DESIGN.md.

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

## Schematic-derived hardware topology

```mermaid
flowchart LR
    subgraph MCU["STM32F407ZGT6"]
        SWD["SWD PA13/PA14 + NRST"]
        U1["USART1 PA9/PA10 diagnostics"]
        SI2C["Software I2C PE0/PE1"]
        I2C2["I2C2 PF0/PF1"]
        SPI2["SPI2 PB13/PC2/PC3"]
        LCD["FSMC LCD + GPIO control"]
        SDIO["SDIO PC8-12 + PD2/PF3"]
        GPIO["Buttons and indicators"]
        I2S["I2S3 PC7/PB3/PB4/PB5/PA15"]
    end

    STLINK["ST-LINK V2.1 STM32F103CBT6"]
    ENV["U8 AHT21/AHT10-discrepant 0x38"]
    LIGHT["AP3216C 0x1E + PG13"]
    IMU["ICM20608-G 0x68 + PG12"]
    AUDIO["ES8388 0x10<br/>mic/output"]
    WIFI["RW007<br/>CS PF10, busy PG11, reset PG15"]
    FLASH["W25Q128<br/>CS PB12"]
    BUTTONS["UP PC5 / DOWN PC1 / LEFT PC0 / RIGHT PC4"]
    LEDS["Red PF12 / Blue PF11 active-low"]
    BUZZ["Buzzer PB0"]
    MATRIX["LED matrix PF2/PA7 SK6805"]
    LCDDEV["ST7789V3 240x240"]
    SD["microSD SDIO"]

    STLINK <--> SWD
    STLINK --> U1
    SI2C --> ENV
    I2C2 --> LIGHT
    I2C2 --> IMU
    I2C2 --> AUDIO
    SPI2 --> WIFI
    SPI2 --> FLASH
    GPIO --> BUTTONS
    GPIO --> LEDS
    GPIO --> BUZZ
    GPIO --> MATRIX
    LCD --> LCDDEV
    SDIO --> SD
    I2S --> AUDIO
```

## Shared bus and peripheral design

- **I2C2** shares PF1 SCL and PF0 SDA among AP3216C `0x1E`, ICM20608-G `0x68` and ES8388 `0x10`. The Step 2.3 diagnostic has one synchronous caller. Future sensor and audio tasks will serialize complete transactions through a common owner or mutex. Step 2.3C verified logical idle and physical ACKs at all three addresses. Concurrent FreeRTOS access and peripheral operations await later tests. [I2C2 design and timeout policy](HARDWARE_I2C2_DESIGN.md)
- **Software I2C** uses PE0/PE1 for U8. The schematic shows pull-ups. Address 0x38 responded in the probe and produced environmental measurements in Step 2.2C. The fitted part number remains unresolved.
- **SPI2:** RW007 and W25Q128 share PB13/PC2/PC3. PF10 and PB12 are separate chip-select owners and must remain mutually exclusive under a mutex. RW007 reset PG15 and busy PG11 need explicit lifecycle handling.
- **RW007:** boot-selection and SPI multiplexing, firmware version, transport protocol, and timing remain unverified. No network driver implementation is authorized until these details are known.
- **PA7:** LED-matrix SK6805 data may conflict with alternate peripheral use. The PA7 peripheral mode must be resolved explicitly before firmware initialization.
- **LCD:** ST7789V3 is FSMC 8-bit, not a direct SPI display. FSMC timings, reset/backlight polarity, and tearing behavior remain hardware-dependent.
- **I2S3/audio:** ES8388 control shares I2C2, while I2S3 uses PC7/PB3/PB4/PB5/PA15. Audio scope remains conditional on physical microphone/output verification.

## Local inputs and output safety

- UP PC5, DOWN PC1, LEFT PC0, and RIGHT PC4 are active-low and require independent press/release debounce, stable-state filtering, and repeat policy.
- Red PF12 and blue PF11 are active-low. Safe defaults are proposed as OFF (inactive/high) before remote control is enabled.
- Buzzer PB0 is transistor-controlled; the active level is unverified. It must default inactive until the driver circuit is confirmed.
- Local and remote control arbitration will be serialized and priority will be documented in firmware design, but no priority algorithm is implemented in this step.
- Reset NRST remains a dedicated hardware reset and must never be redefined as a GPIO.

## USART1 diagnostics

Step 1.7 configures USART1 on PA9 TX and PA10 RX, alternate function 7, with 115200 baud, 8 data bits, no parity, one stop bit, and no hardware flow control. The mapping and AF are listed in the official [STM32F407 datasheet](https://www.st.com/resource/en/datasheet/stm32f407ze.pdf#page=57). A user-provided Step 1.8 capture contains the startup banner and periodic records received through the reported COM5 ST-Link Virtual COM Port. The source and runtime evidence support the diagnostic UART path; exact board markings, original upload transcript, and direct electrical measurements remain unavailable.

The Step 1.7 tasks own only the documented active-low red PF12 and blue PF11 LED outputs. Red toggles every 250 ms and blue every 1000 ms. Both pins are preloaded OFF before output mode. Fatal handling selects red ON/blue OFF when GPIOF was initialized. No sensor, Wi-Fi, or application logic is implemented by these diagnostic outputs.

COM5 is user-reported as an ST-Link Virtual COM Port at USB VID:PID `0483:374B`. Enumeration alone verifies only the VCP; the separate serial capture demonstrates diagnostic output. Exact board markings and an SWD/upload transcript remain unrecorded.


## Phase 2 Step 2.1 software I2C foundation

The current software implementation is a HAL-independent byte/condition state machine with a small STM32 GPIO adapter. The isolated address-probe and environmental images each use it; the default Step 1 diagnostic firmware does not initialize or use the bus. The adapter selects GPIOE PE0/PE1 open-drain, no internal pulls, and releases both pins at initialization. It uses the Cortex-M4 DWT cycle counter after system-clock setup, with checked progress, wrap-safe unsigned deltas, short bounded delays, and bounded transaction/clock-stretch timeouts.

Synchronous calls are not ISR-safe or internally serialized. Future use must have one bus owner or a caller-owned mutex held for one complete bus transaction, and must release it during the sensor conversion delay. Recovery is limited to nine SCL pulses and a STOP if SDA releases. The bus is separate from shared hardware I2C2. The nominal 100 kHz target, GPIO edge timing, electrical levels, and recovery behavior are not physically verified. See ENVIRONMENTAL_SENSOR_DESIGN.md.

## Phase 2 Step 2.2 isolated environmental diagnostic

The AHT candidate is deliberately isolated in the desksense_step2_env PlatformIO environment and separate main entry point. It reuses the existing GPIO software-I2C bus (PE0 SCL, PE1 SDA), HAL clock/timebase, diagnostic USART, and LED error indication. It is not wired into the planned application sensor task or system data flow. The diagnostic main runs synchronously and does not start the FreeRTOS scheduler, create a task, or add a bus mutex. The existing default diagnostic and address-probe environments remain separate. Model-specific initialization is withheld until U8 identity and exact authoritative protocol instructions are established; measurements are rejected rather than replaced with defaults when readiness or validation fails.

The Step 2.2C captures verify output from this isolated path. Future MQTT telemetry can carry the two numeric measurements, validity, error, per-boot sequence and device uptime. An InfluxDB writer will need a wall-clock timestamp and boot/session context for reliable time series and gap detection. [Serial field definitions and hardware results](../verification/PHASE2_STEP2.2_FINAL_REPORT.md)

## Step 2.4A isolated AP3216C polling

The new profile uses the single-owner I2C2 wrapper for the AP3216C candidate at seven-bit 0x1E. It reads ALS, PS and IR as independent low/high register pairs, reports channel validity, and prints provisional lux under its documented conversion conditions. The diagnostic runs outside the planned FreeRTOS acquisition tasks. Step 2.4C verified the isolated path on the board, with 130 valid records after reset. Concurrent acquisition and telemetry remain later phases. [Capture analysis](../verification/PHASE2_STEP2.4_FINAL_REPORT.md) [AP3216C design](AP3216C_DESIGN.md)

## Step 2.5A isolated ICM20608-G polling

The IMU diagnostic is a separate build profile. Its single synchronous caller owns I2C2 through the existing adapter. It checks identity, verifies the range and filter registers, and reports raw and converted readings with explicit validity. Motion is a provisional helper applied to valid samples only. The diagnostic uses TIM6 and the existing bounded USART1 transport. It starts no FreeRTOS tasks. Combined sensor scheduling and interrupt handling belong to later integration. [IMU design](ICM20608_DESIGN.md)
