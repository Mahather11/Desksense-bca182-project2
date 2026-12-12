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
- Schematic pin mappings are documented in `PIN_MAPPING.md`; user-provided probe output reports an ACK via the configured PE0/PE1 path, but independent pin continuity and other mappings remain unverified.
- Open discrepancy: assignment requires AHT10, but schematic U8 is labeled AHT21.
- Open uncertainty: RW007 firmware, boot-selection sequence, and transport protocol are not established.

## Current implementation status

- Phase 0 and the defined Phase 1 diagnostic-foundation scope through Step 1.9A are complete.
- The new continuity capture has one startup banner followed by 120 consecutive one-second records through the 120-second runtime mark.
- The earlier 368-record capture remains preserved at `verification/phase1-step1.8-hardware-serial.txt`; its analysis is historical and separate from the new result.
- The `desksense_hw11` build and all 13 documented host checks pass.
- Step 2.1C verified the address probe. Step 2.2C verified temperature/humidity acquisition in the isolated candidate diagnostic. The physical U8 model remains unresolved.

## Hardware and environment uncertainties

- The architect-reviewed user photographs identify the PCB marking as HW: V1.1; the MCU package marking is unreadable. The agent did not personally inspect those photographs.
- User-provided host evidence identifies COM5 as STLink Virtual COM Port, VID:PID `0483:374B`; this identifies the VCP enumeration but is not a unique device serial number or a substitute for a physical-marking record.
- Firmware reports PLL/system clock fields; no independent clock measurement is recorded.
- LED visibility is user-reported; the 250 ms/1000 ms cadence has not been instrumented.
- The 30-minute integrated reliability test belongs to Phase 6. Both the Phase 1 continuity evidence and Step 2.2C measurement run have narrower diagnostic scopes.
- AHT10/AHT21 and RW007 firmware/boot/protocol remain unresolved.

## Remaining evidence limits and later-phase requirements

1. PCB revision HW: V1.1 is reported from architect-reviewed user photographs; MCU package marking is unreadable. The older Phase 1 upload transcript remains unavailable; the recovered original Step 2.1 upload transcript is present at `verification/evidence/phase2-step2.1-upload.txt`.
2. LED operation was observed by the user; precise physical LED timing was not instrument-measured. PLL and bus values are firmware-reported; oscillator accuracy was not independently measured.
3. The 30-minute full-system reliability requirement belongs to Phase 6 and is not a blocker to diagnostic-foundation closure.
4. Broader hardware and application requirements remain open. The environmental candidate passed ready-state acquisition, preliminary response, manual reset recovery and two-minute continuity.

## Completed and pending work

**Completed:** Diagnostic-foundation closure through Step 1.9A. The new capture shows 120 continuous post-banner records, zero faults, stable heap, and task-stack high-water margins. Reproduced build: RAM 17,308/131,072 bytes; flash 12,200/1,048,576 bytes. Host test: 13 checks passed. See `verification/PHASE1_FINAL_REPORT.md`.

**Remaining** — Retain the Phase 1 evidence limits and the open U8 identity, reference accuracy, electrical characterization and unready-state initialization items. Integrated FreeRTOS sensing is pending.

## Next recommended action

Step 2.5C verified isolated IMU operation, the readable image's ST-LINK programming, and 22 qualifying powered resets. Step 2.5F records project-owner authorization for buffered startup evidence; no instructor approval artifact is available. Three cold captures contain 183 summaries and 1,812 valid samples with six complete two-dump boot records. Formal closure is CLOSED for the isolated implementation scope; any instructor-controlled rubric confirmation remains pending. Step 2.6E.3A verifies integrated environmental and optical operation on the target for its measured scope. Verify actual shared I2C2 ownership and the motion timing budget before enabling concurrent hardware I2C2 acquisition. Physical automatic bus clear remains INCONCLUSIVE. [Final report](../verification/PHASE2_STEP2.5_FINAL_REPORT.md)

Evidence limitations: Capture C original size is 17,642 bytes and original SHA-256 is `f07b66f1efeb372e6f26b0dc7ded58043a6956b21d5e91e523ba80f36988b805`; the normalized local copy is 17,564 bytes and SHA-256 `0693d4590e9b7743290c68043d881f3a45eda23a8da6980d8f384d6f84964607`. d0=1 proves PINRST was set but not POR/cold power-on by itself. Operator power-cycle confirmation is separate evidence.

## Step 2.6C implementation status

The integrated foundation now creates one priority-inheritance I2C2 mutex. The wrapper provides bounded acquisition, ownership validation, wait/ownership statistics, timeout and owner-mismatch counters, and recursive-lock rejection.

Mocked host tests cover 50 cases. No real hardware contention or priority inheritance is claimed. No AP3216C or ICM20608 task currently uses the mutex.

## Step 2.6B implementation status

The ninth `desksense_step2_integrated` environment is software-verified. It uses a 32 KiB isolated FreeRTOS heap, one foundation task, TIM6 HAL timebase, FreeRTOS SysTick, USART1 health reporting, and existing fault hooks. It does not create sensor tasks, snapshots, I2C2 mutex logic, Wi-Fi, MQTT, or production sensor acquisition.

Clean integrated memory after Step 2.6C is 33,408 bytes RAM and 13,172 bytes Flash. ELF verification confirms one `main`, the 32 KiB `ucHeap`, SVC/PendSV/SysTick/TIM6 handlers, FreeRTOS scheduler symbols, I2c2BusMutex_Create, and Cortex-M4F hard-float ABI.

No production sensor task, snapshot queue, sensor use of I2C2 mutex, Wi-Fi, MQTT, LCD, button, buzzer, or LED-matrix application behavior was implemented. The mutex synchronization foundation is complete; production I2C2 task use remains for later authorized work.

## Instructions for future AI agents

Read this file plus `PROJECT_REQUIREMENTS.md`, `ROADMAP.md`, and `PROGRESS.md` before implementation. Inspect Git state and preserve user files. Work only on the authorized phase/step; do not infer requirements or board mappings; keep provisional decisions labeled. Do not install software, alter global settings, commit, push, flash, or proceed to another phase without approval. Use real test results only and update progress/handoff/verification after authorized implementation.


## Phase 2 Step 2.1 initial software handoff (before physical probe)

The authorized Step 2.1 work is complete in software. It adds a hardware-independent software I2C core, an STM32 PE0/PE1 open-drain/DWT adapter, host mock tests, an isolated one-shot probe environment, and the environmental sensor comparison/procedure. The default desksense_hw11 diagnostic image remains available and builds unchanged in memory use.

Aosong AHT10 V1.1 and AHT21 V1.0 (May 2021) manuals document the same 7-bit address 0x38 but different power-up and initialization details; the AHT10 manual itself has a calibration-bit discrepancy. An ACK does not identify U8. No driver was selected. Physical U8 marking, board revision, electrical waveform, and sensor response remain unverified. No upload, COM access, or physical board operation occurred.

Host tests: 48 software I2C checks and 13 existing diagnostic checks passed. Both target environments pass clean build validation; actual memory/build outputs are preserved in verification/evidence/phase2-step2.1-soft-i2c-build.txt. The next practical step is to follow verification/PHASE2_STEP2.1_HARDWARE_TEST.md manually to record board/U8 identity and probe behavior. Step 2.2 remains gated.

## Phase 2 Step 2.1C handoff update

The user-provided hardware probe capture reports a successful address-level ACK at 0x38 through the firmware-configured PE0/PE1 bus. Architect-reviewed user photographs report the PCB as RT-Spark Spark-1 revision HW: V1.1; those images are not stored in the repository and were not personally inspected by this agent. The MCU and U8 package markings remain unreadable.

The recovered original file `verification/evidence/phase2-step2.1-upload.txt` records isolated probe programming and verify through ST-LINK, including `Verified OK`; the user states it was recovered and cleaned, not newly produced. Its SHA-256 is `9A42420BBA978C479B3B655B8311AFD58F8A14D06F455EAD46DB426D0EC3F26D`. The serial capture establishes probe execution and one ACK only; it does not identify U8 or show sensor measurements, waveform, pull-up values, or FreeRTOS acquisition.

The assignment requires AHT10 while the schematic labels U8 AHT21. Both candidates use 0x38, so protocol selection remains blocked on a legible part marking or authoritative revision-specific BOM/model evidence. Step 2.2 has not begun. See `verification/PHASE2_STEP2.1_FINAL_REPORT.md`.

## Current handoff after Step 2.2C

Step 2.2 has a separately buildable desksense_step2_env diagnostic and original candidate driver. Its software-only status is PASS: 71 AHT checks, 48 software-I2C checks, and 13 diagnostic checks pass; clean builds pass for the default diagnostic, the Step 2.1 address probe, and the candidate image. Current memory reports are 17,308/12,200 B (RAM/flash), 636/11,324 B, and 764/12,824 B respectively. The candidate adds no scheduler task and does not start FreeRTOS; it adds 128 B static RAM and 1,500 B flash relative to the probe image.

Two saved captures demonstrate ready-state acquisition. The response run yielded 53 valid records and the continuity run produced 62 valid records spanning 121.896 seconds. The exact U8 part and Step 2.2 programming transcript remain unresolved.

### Step 2.3 hardware I2C2 foundation

The isolated `desksense_step2_i2c2_probe` profile configures PF1 SCL and PF0 SDA, AF4 open-drain at a 100 kHz target. It attempts only AP3216C 0x1E, ICM20608-G 0x68 and ES8388 0x10. The PG13 and PG12 interrupt pins are outside the address test. The separate environmental path still uses PE0/PE1 and the Step 2.2C acceptance remains in force.

Step 2.3C verified all three addresses on the first attempt after the operator-reported reset. The saved capture establishes diagnostic execution. The original upload transcript is unavailable. The four builds and 200 host checks were reproduced. Later acquisition tasks will need one I2C2 owner and an advancing TIM6 HAL tick. [I2C2 design](HARDWARE_I2C2_DESIGN.md) · [Step 2.3C report](../verification/PHASE2_STEP2.3_FINAL_REPORT.md)

### Proposed Step 2.4 AP3216C ambient light and proximity

1. Start with the fitted-part documentation and the Lite-On Semiconductor AP3216C manufacturer datasheet Rev 0.80 as a reference. Review the I2C specification and register descriptions on pp. 8–22. Confirm register addresses, reserved bits, access modes, reset values, timing, byte order, range scaling and flag semantics against the applicable revision before writing code. PF1 is I2C2 SCL, PF0 is SDA, seven-bit `0x1E` maps to HAL `0x3C`, and PG13 is the schematic-derived interrupt pin. Step 2.3C verified the ACK at `0x1E`. [AP3216C manufacturer datasheet mirror](https://dtsheet.com/doc/949392/liteon-ap3216c)
2. Use an isolated USART polling diagnostic with a documented power-up wait. Read the system configuration first and set only the documented mode and range bits needed to enable ALS and PS. Verify the selected configuration by readback. Keep PG13 interrupts deferred. Base the first-sample delay and poll cadence on the selected integration times and mode, and record configuration and sample age.
3. Read each low data register before its high register so the high byte matches the same sample. Verify the 16-bit ALS and 10-bit PS decoding against the manufacturer bit tables. Report ALS counts and convert to lux only with the documented scaling for the active range. Report PS raw counts, object status and IR overflow. Reject samples when the documented flags or transport result make them invalid. Zero can be valid when the read succeeds and data is fresh and otherwise valid. Raw PS counts lack a calibrated distance conversion.
4. Reuse the existing bounded HAL register APIs. Keep one I2C2 owner for the diagnostic and serialize complete transactions when shared with FreeRTOS. Release ownership during conversion waits. Report timeout, NACK, busy and stale or invalid data explicitly. Bound retries, recheck idle before retrying, and require a verified recovery policy before resetting the shared controller or replaying failed writes.
5. Add host cases for register access order and configuration, ALS range conversion, PS packing and flags, valid zero, overflow, stale data and transport errors. For physical acceptance, document repeatable ALS response under controlled illumination changes and PS response with a target removed and introduced under consistent lighting. Record setup, raw values and flags, and separate response testing from accuracy calibration. Review PG13 interrupts only in a separately authorized follow-up.

### Step 2.4A implementation status

The new `desksense_step2_ap3216c` image implements the polling path proposed above. It preserves the existing range and calibration registers, checks default PS timing, verifies mode 3, and reports independent channel validity. Lux is a Rev 0.86 estimate with unity calibration and a non-full-scale raw result. The baseline 200 checks and 367 new mock checks passed. Initial and clean builds passed for all five profiles. Step 2.4C subsequently verified the ST-LINK transcript, independent channel acquisition, operator-confirmed responses and 129.129 seconds of continuity after manual reset. [Driver design](AP3216C_DESIGN.md) · [Hardware test](../verification/PHASE2_STEP2.4_HARDWARE_TEST.md)

### Historical Step 2.5 proposal (before implementation)

1. Use the verified PF1 SCL / PF0 SDA hardware I2C2 path at 0x68, shifted once to HAL argument 0xD0. The Step 2.3 ACK proves an address response. Before any configuration or reset, read `WHO_AM_I` at register `0x75` and compare with the ICM20608-G value `0xAF`. An unexpected ID stops initialization. Compare the official documents and fitted marking for any suspected related variant before accepting another ID or register map. PG12 is the schematic interrupt pin. Begin with an isolated polling diagnostic. [TDK InvenSense RM-000030 Rev 1.0, §3.28](https://invensense.tdk.com/wp-content/uploads/2015/03/RM-000030-v1.0.pdf#page=21)
2. Apply the documented power-up and wake settling windows. If reset is needed after identity verification, issue one device reset and use a bounded wait for the self-clearing bit. Verify wake from the default sleep state, the documented `CLKSEL=1` automatic PLL selection, and enabled accelerometer and gyro axes. Read back the full-scale, sample-rate and filter settings. Start by evaluating ±2 g and ±250 degrees/s. For a 50 Hz candidate rate, enable the filtered 1 kHz path and verify that the selected filter mode permits divider 19. Select the gyro and accelerometer low-pass settings from the tables for the chosen sample rate. Keep all settings and data-ready status observable. [TDK register map §§3.6–3.10 and 3.24–3.25](https://invensense.tdk.com/wp-content/uploads/2015/03/RM-000030-v1.0.pdf#page=8)
3. Use the existing bounded I2C2 register API with one owner and a data-ready check. Read the contiguous accelerometer, temperature and gyro registers from `0x3B` through `0x48` in one burst. Verify register update coherency against the part documentation and reject partial frames or invalid timings. Decode paired high/low bytes as signed 16-bit values. With the proposed full scales, divide accelerometer counts by 16,384 for g and multiply by 9.80665 for m/s². Divide gyro counts by 131 for degrees/s. Choose scale factors from the read-back configuration and report saturated or invalid data explicitly. [TDK DS-000081 Rev 1.0, §§3.1–3.3 and 6.3](https://invensense.tdk.com/wp-content/uploads/2015/03/DS-000081-v1.01.pdf)
4. Add host tests for unsupported IDs, reset and wake timeout, config masks and readback, rate and scale conversion, signed limits and byte order, complete burst/error handling, and motion debounce. On hardware, first record stationary gyro bias and the magnitude of gravity. Then change the board orientation to verify that the gravity component moves between axes with the expected sign. Record repeated manual movements and stationary intervals. Derive a preliminary motion indicator from measured stationary variation with hysteresis or consecutive samples, and check for missed motion and false triggers. Keep the diagnostic isolated and defer PG12 interrupt and multi-task integration to separate verification.

### Step 2.5A handoff before physical testing

The driver uses the established PF1/PF0 I2C2 bus, address 0x68 and a 0xAF identity gate. The selected profile uses 100 Hz sensor output, ±2 g, ±250 degrees/s and a 100 ms host poll. The implemented initialization preserves factory offsets and uses wake and readback without issuing a device reset. The documented data-ready source is enabled in the sensor for polling. STM32 PG12 and EXTI remain unused. The firmware keeps raw values and reports invalid conversions explicitly.

All 1,478 strict GCC host checks and six initial and clean PlatformIO builds passed. Host tests cover a retained data-ready enable bit after an MCU-only reset. Physical candidate ID, actual motion response and continuity still need evidence. Run the manual test before closure. Step 2.6 requires separate authorization. [Design](ICM20608_DESIGN.md) · [Build evidence](../verification/evidence/phase2-step2.5-icm20608-build.txt) · [Hardware procedure](../verification/PHASE2_STEP2.5_HARDWARE_TEST.md)

Use `desksense_step2_icm20608_readable` for manual observation and `desksense_step2_icm20608` to collect per-sample evidence. The optional one-second display preserves 100 ms motion updates and latches events between summaries. Both builds and 1,529 host checks passed. [Commands and field meanings](../verification/PHASE2_STEP2.5_HARDWARE_TEST.md#optional-one-second-view)

### Step 2.5D handoff before final evidence review

The pre-recovery full-rate capture reproduces the reported 1,298 valid records over 130.991 s. Its supplied and local checksums differ. Keep the original as found. Step 2.5D passed software validation with bounded open-drain recovery before the unchanged probe and identity gate. Next, manually exercise cold and repeated warm resets on the readable image, and save actual recovery and continuity evidence if the fault recurs. Physical recovery remains open. [Manual verification](../verification/PHASE2_STEP2.5_HARDWARE_TEST.md#step-25d-cold-and-warm-reset-verification)

### Step 2.5E boot-record diagnostic

The `desksense_step2_icm20608_coldboot` profile starts I2C/sensor initialization immediately, records reset and startup stages in a 32-entry bounded RAM ring, and repeats a labeled boot-generated record every 30 seconds. It does not wait for COM5, alter ICM timing, or substitute fabricated success values.

Host validation added 75 checks. All eight PlatformIO environments clean-build; the coldboot image uses 1,716 B SRAM and 20,492 B Flash. The live-capture requirement remains active unless project acceptance explicitly approves buffered evidence. Physical automatic I2C2 recovery remains INCONCLUSIVE.

### Step 2.6 planning handoff

**Planning and next implementation milestone only.** Reuse the isolated environmental, AP3216C and ICM20608 drivers and leave the existing diagnostic build profiles available. The environmental AHT10/AHT21 identity discrepancy remains open. The integrated foundation, mutex and snapshot IPC are software-verified through Step 2.6D. Production sensor tasks and reporting await separate authorization. Physical automatic bus recovery remains INCONCLUSIVE.

| Proposed role | Target period | Initial priority | Initial stack budget |
|---|---:|---:|---:|
| Motion acquisition and motion state | 100 ms | 3 | 512 words |
| AP3216C acquisition | 1,000 ms | 2 | 384 words |
| Environmental acquisition | 2,000 ms | 2 | 384 words |
| Readable serial reporter | 1,000 ms | 1 | 512 words |

These are starting allocations with 1,792 words (7,168 bytes) of task stack before TCBs, queues, mutex and scheduler overhead. Confirm minimum heap and task stack high-water marks under concurrent activity before accepting the budgets. Use absolute periodic waits and instrument acquisition lateness and processing duration. TIM6 remains the HAL tick. FreeRTOS SysTick remains at its configured 1,000 Hz.

1. Complete startup bus checking before concurrent access. Use a shared priority-inheriting I2C2 mutex for complete HAL register transactions, including repeated START. Release it during conversion waits. Give any permitted recovery one exclusive owner and quiesce pending users first. Preserve the current bounded timeouts and startup recovery policy. Keep target reset and write replay outside unreviewed automatic recovery. The environmental driver retains its separate PE0/PE1 software bus and existing readiness gate.
2. Publish one latest timestamped snapshot per sensor using length-one queues and overwrite semantics. Create the queues and I2C2 mutex once at startup from the existing FreeRTOS heap. The current configuration enables dynamic allocation and disables static allocation. Check setup failures and avoid allocations in acquisition and reporting loops. Include planned-period sequence, acquisition completion tick, last successful tick, raw/scaled data where applicable, validity and error. Consumers compare elapsed ticks using wrap-safe subtraction. Track staleness separately from a recent failed read. Start with a three-period stale deadline per sensor and refine it from timing evidence.
3. Keep motion confirmation in the 100 ms acquisition path. Carry a monotonic motion event counter with the snapshot so a later overwrite cannot erase a brief confirmed event. Track the latest event timestamp and retain the per-window motion and peak values for the reporter.
4. Give the reporter sole UART ownership. Poll or peek snapshots at its own one-second cadence. Bound line formatting and transmit time so slow serial output does not delay sensor acquisition. Validate all three cadences, timeout/error/stale handling, retained events, I2C2 mutual exclusion, normal restart, stack headroom and continued operation under load.
5. Preserve the original diagnostics as regression and evidence entry points. Keep the unresolved genuine SDA-low recovery and post-clear continuity case in Phase 6 reliability verification. Capture it only if it occurs naturally or under a separately approved safe test plan. No instructor requirement changes.

### Step 2.6D implementation handoff

The integrated startup creates its three typed latest-value queues and the existing I2C2 mutex before the scheduler. Each future acquisition task keeps responsibility for its private snapshot, attempt ticks and counters. The next reporter can read peeks, evaluate freshness from the current tick, and commit its per-consumer motion cursor only after successful output. The eight isolated profiles remain available.

All 2,126 host assertions and nine builds passed. On the real target, integrated execution, FreeRTOS timing and priority inheritance remain unverified. The Step 2.6D review found an early owner-mismatch return before the kernel wait. Step 2.6E.1 corrected it. Concurrent hardware I2C2 use still requires target contention verification. The independent environmental producer can be developed in the next authorized step. [Snapshot design](INTEGRATED_FIRMWARE_DESIGN.md#step-26d-typed-snapshots-and-ipc) · [Step 2.6D build and host evidence](../verification/evidence/phase2-step2.6d-snapshot-ipc-build.txt)

### Step 2.6E.1 implementation handoff

Normal I2C2 mutex contention reaches the FreeRTOS wait with the requested 0–50 tick timeout. Recursive takes and unauthorized releases are rejected. Existing snapshot IPC and health reporting remain intact. Host assertions passed 2,409/2,409 and all nine builds passed. Proceed with the independent environmental producer only when authorized. Real priority inheritance, integrated execution, and sensor transaction timing remain open. [Runtime contention procedure](INTEGRATED_FIRMWARE_DESIGN.md#later-runtime-contention-verification) · [Step 2.6E.1 evidence](../verification/evidence/phase2-step2.6e1-mutex-contention.txt)

### Step 2.6E.2 implementation handoff

The environmental producer owns PE0/PE1 and publishes each candidate attempt using the existing typed IPC. It runs at priority 2, with a 2,000 ms grid and 384-word stack. The foundation health task remains responsible for bounded serial output and evaluates freshness on its local peek. Producer timing helpers can be reused by subsequent tasks. Retain the independent diagnostic images for regression and evidence.

All 2,444 assertions and nine builds passed. The clean integrated build uses 33,428 B SRAM and 18,040 B flash with the isolated 32 KiB heap. Hardware still needs startup, acquisition, timing and stack/heap verification. This environmental task is the baseline for Step 2.6E.3. Concurrent hardware I2C2 use remains gated on contention verification. [Step 2.6E.2 verification evidence](../verification/evidence/phase2-step2.6e2-environmental-task-build.txt)

### Step 2.6E.3 implementation handoff

Optical acquisition is implemented at priority 3, with a 512-word stack and a 1,000 ms release grid. Integrated main owns PF1/PF0 I2C2 startup and recovery. The AP3216C task is the sole runtime hardware I2C2 user. It publishes independent channel validity through the optical queue and leaves PE0/PE1 environmental acquisition independent.

All 2,505 assertions and nine builds passed. The clean integrated build uses 33,532 B SRAM and 26,004 B flash with the reserved 32 KiB heap. The next software-only motion task work can proceed after separate authorization. Step 2.6E.3A subsequently verified single-optical operation. Concurrent optical and IMU target execution still requires bounded mutex contention and priority-inheritance evidence and verification of the 100 ms motion response budget. Exact AHT identity and AP3216C lux calibration remain open. [Integrated target checks](INTEGRATED_FIRMWARE_DESIGN.md#target-checks-before-concurrent-i2c2-acquisition) · [Step 2.6E.3 evidence](../verification/evidence/phase2-step2.6e3-optical-task-build.txt)

### Step 2.6E.3A hardware handoff

The integrated image programmed and verified through ST-LINK. Step 2.6E.3A passed for the observed reset, 118 seconds of post-reset continuity, and valid environmental and optical acquisition. The raw upload and serial evidence copies preserve both original hashes and all partial records. Heap and stack measurements apply to the tested workload. Physical automatic I2C2 recovery remains inconclusive. [Hardware report](../verification/PHASE2_STEP2.6E3A_HARDWARE_REPORT.md)

Step 2.6E.3B verified handoff, timeout and effective priority on the separate test mutex. Concurrent optical and IMU acquisition remains gated on actual shared I2C2 timing and the 100 ms motion response budget. [Diagnostic plan](INTEGRATED_FIRMWARE_DESIGN.md#step-26e3b-target-contention-diagnostic-plan)

### Step 2.6E.3B software handoff

The dedicated contention profile passed software verification. The subsequent target capture is recorded below. The nine existing firmware binary hashes match the baseline. The synthetic test uses its own mutex and leaves the production optical and environmental tasks in their normal paths. Passing this diagnostic provides target kernel evidence. Shared optical and IMU bus timing and the 100 ms motion response still need separate evidence. [Manual hardware test](../verification/PHASE2_STEP2.6E3B_HARDWARE_TEST.md)

### Step 2.6E.3B hardware handoff

The saved contention capture is a functional PASS. The two-second departure from the planned observation needs owner disposition. The verified trace includes ten complete repetitions, all 200 events, and sixteen post-verdict health records. Both archived raw files match the originals byte for byte. The 2,560-assertion and ten-build record remains separate. [Hardware report](../verification/PHASE2_STEP2.6E3B_HARDWARE_REPORT.md)

Step 2.6E.4 subsequently implemented the priority-4 motion task on I2C2 `0x68` at a nominal 100 ms with a 768-word stack. Preserve validated register boundaries and motion-event semantics. The diagnostic mutex trace supplies kernel evidence. Actual shared-bus ownership, safe target timing, and the motion deadline still need verification before concurrent production acquisition. [Motion plan](INTEGRATED_FIRMWARE_DESIGN.md#step-26e4-motion-acquisition-plan)

### Step 2.6E.4 implementation handoff

The normal integrated image now includes motion acquisition at priority 4, a 100 ms period and a 768-word stack. Its I2C2 adapter shares the existing production mutex, retains the status/burst/status group, and releases ownership before conversion, wake and retry waits. Budget denials and measured deadline misses are separately visible. The synthetic-contention image and eight other firmware binaries match prior hashes.

The next step is a separately authorized Step 2.6E.5 target capture. Measure motion release-to-completion and mutex timing distributions, validate optical and environmental continuity and confirm motion response and memory margins. The separate mutex diagnostic's functional PASS is not evidence of shared optical/IMU timing. [Concurrent acquisition plan](INTEGRATED_FIRMWARE_DESIGN.md#step-26e5-concurrent-acquisition-verification-plan) · [Build evidence](../verification/evidence/phase2-step2.6e4-motion-task-build.txt)
