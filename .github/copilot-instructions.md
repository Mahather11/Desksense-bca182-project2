# DeskSense Copilot instructions

These instructions apply to future AI-assisted work in this repository.

## Before starting

- Read `documentation/PROJECT_REQUIREMENTS.md`, `documentation/ROADMAP.md`, `documentation/PROGRESS.md`, and `documentation/PROJECT_HANDOFF.md` before implementation. Read the relevant architecture, inventory, sources, and verification documents as needed.
- Treat the architect-reviewed summary of `BCA182 - Project 2.pdf` as the requirements baseline for this reconciliation. The original PDF is not required in the repository. Do not claim to have personally inspected the PDF or invent page references beyond the supplied summary.
- Work only on the phase and step explicitly authorized by the user. Do not silently expand scope or proceed to a later step.
- Preserve existing user files and working functionality. Inspect the worktree before editing and integrate any existing user changes.

## Engineering constraints

- Do not assume board pin assignments, fitted-module details, or peripheral interfaces. Confirm them from official documentation and record the source.
- For pin-mapping work, distinguish `SCHEMATIC-DOCUMENTED`, `PHYSICAL-CONFIRMATION-PENDING`, `SOFTWARE-VERIFIED`, `HARDWARE-VERIFIED`, and `UNVERIFIED`. Never mark a schematic-only item hardware-verified.
- REQ-91 through REQ-97 are derived HW1.1 engineering constraints, not additional official assignment rubric requirements.
- Preserve documented discrepancies such as assignment AHT10 versus schematic U8 AHT21 and unresolved RW007 firmware/boot/protocol information.
- Follow the required RT-Spark Spark-1 STM32F407ZGT6, VS Code/PlatformIO, STM32Cube HAL/LL, and FreeRTOS direction. Do not use the Arduino framework.
- Verify dependency versions, licenses, and compatibility before adoption. Do not install dependencies or alter global development settings without user approval.
- Keep proposed/unverified design choices distinct from instructor requirements.
- Never commit credentials, Wi-Fi passwords, MQTT credentials, API keys, or InfluxDB tokens. Use ignored local configuration for secrets and safe examples/placeholders for tracked configuration.

## Verification and evidence

- Separate software verification from physical hardware verification; passing a software test does not prove board operation.
- Never fabricate sensor readings, logs, screenshots, hardware evidence, or test results. Mark unperformed checks `NOT TESTED`.
- Run the narrowest appropriate tests after modifications and report commands and outcomes accurately. Preserve and investigate existing failures without disguising them.
- Do not claim a hardware feature works without actual hardware verification and retained evidence.

## Scope and handoff

- Make small, focused changes that satisfy the authorized task.
- After implementation work, update `documentation/PROGRESS.md`, `documentation/PROJECT_HANDOFF.md`, and the relevant verification/evidence records.
- Do not automatically commit, push, flash hardware, change the active board, or proceed to the next phase. Wait for explicit human approval.
