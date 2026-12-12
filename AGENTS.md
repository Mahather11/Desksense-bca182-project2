# DeskSense agent instructions

Before implementation, read documentation/PROJECT_REQUIREMENTS.md, documentation/ROADMAP.md, documentation/PROGRESS.md, and documentation/PROJECT_HANDOFF.md in full. Read the relevant architecture, hardware inventory, pin mapping, environment, source, and verification documents as needed.

Continue this repository and its existing design. Do not restart, regenerate, or unnecessarily restructure it. Work only on the phase and step explicitly authorized by the user. Inspect the current source and Git working tree before making changes, and preserve all existing user changes and verified functionality.

Treat the architect-reviewed BCA182 requirements recorded in the repository as the requirements baseline. Do not request or download the excluded assignment or schematic PDFs. Use the documented schematic-derived hardware mappings as the only pin reference. Keep schematic-documented, software-verified, hardware-verified, pending, and unverified behavior distinct; never infer hardware results.

Use STM32Cube HAL/LL and FreeRTOS on the RT-Spark STM32F407ZGT6. Do not introduce Arduino, RT-Thread, or copy LabSentinel source, identifiers, application logic, dashboard layouts, or documentation. Use properly licensed dependencies, record versions and licenses in documentation/SOURCES.md, and preserve required attribution.

Keep credentials and local secrets out of tracked files and logs. Never fabricate sensor readings, test results, terminal output, screenshots, or hardware evidence. Distinguish compile-only validation from physical hardware verification.

Run the narrowest appropriate tests and builds after changes. Report exact commands, actual results, limitations, and blockers. Update documentation/PROGRESS.md and documentation/PROJECT_HANDOFF.md after every implementation task, along with relevant verification and evidence records.

Never automatically commit, push, flash, erase, reset, or debug the physical board. Never proceed to another phase or step without explicit human authorization. Do not modify installed framework packages; use reproducible, project-owned build integration.
