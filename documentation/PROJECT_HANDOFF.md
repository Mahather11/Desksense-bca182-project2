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

Review the Step 2.3 hardware I2C2 proposal below for separate implementation authorization. [Step 2.2C evidence and decision](../verification/PHASE2_STEP2.2_FINAL_REPORT.md)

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

### Proposed Step 2.3 hardware I2C2 foundation

1. Reconcile the isolated probe against [PIN_MAPPING.md](PIN_MAPPING.md). The schematic assigns PF1 to I2C2 SCL and PF0 to SDA. AP3216C uses seven-bit address 0x1E and interrupt PG13. ICM20608 uses 0x68 and interrupt PG12. ES8388 shares the bus at 0x10. Physical wiring, address responses and interrupts await testing.
2. Use a separate STM32Cube HAL I2C2 adapter and isolated diagnostic image. Enable GPIOF and I2C2 clocks, select AF4 open-drain on PF1/PF0, check external pull-ups and idle-high lines, and start at a proposed 100 kHz standard mode. Leave the PE0/PE1 software I2C path independent.
3. Keep addresses seven-bit internally. Shift once at the HAL boundary. Use a short fixed timeout and bounded attempt count per known address. Verify that the selected HAL readiness call distinguishes address NACK from busy, timeout and bus errors before assigning diagnostic names. Print address, attempts and result, including any ambiguous HAL error.
4. Use one bus owner in the one-shot probe. Under FreeRTOS, serialize each complete transaction with a single owner or mutex and bounded acquisition. Release ownership during device conversion waits. Keep interrupt-driven acquisition for a later sensor step.
5. Mock the HAL boundary on the host. Test address conversion, the fixed probe list, ACK/NACK, busy, timeout and retry exhaustion. Build the isolated image and existing profiles. A later authorized physical run can capture idle, per-address responses and timing. Address responses alone establish neither identity nor sensor measurements.
