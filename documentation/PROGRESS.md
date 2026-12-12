# Project progress

**Current milestone** — Step 2.6E.4 motion integration is software-verified. The owner proceeded from the Step 2.6E.3B functional PASS with the documented 63-second observation. Step 2.6E.5 target verification remains pending.
**Overall status** — Phase 1 diagnostics, the Step 2.1 address probe and Step 2.2 isolated environmental acquisition have passed their defined scopes. The two-minute run yielded 62/62 valid records, zero missing and zero reported errors. Step 2.3C verified the three I2C2 address responses on the fitted board.
**Step 2.2C evidence** — Review of the operator’s saved captures and local software validation. The physical U8 model, reference accuracy and integrated acquisition remain open. [Final report](../verification/PHASE2_STEP2.2_FINAL_REPORT.md)

## Phase checklist

- [x] **Phase 0 — Repository creation:** Existing Git repository, branch, remote, starter files, and clean baseline confirmed.
- [x] **Phase 1 - Diagnostic foundation scope:** Steps 1.2B-1.9A documentation, build/host checks, and startup-to-120-second diagnostic capture are complete. This closure is limited to the diagnostic foundation; assignment-wide hardware/application requirements remain tracked in `PROJECT_REQUIREMENTS.md` and later phase gates.
- [ ] **Phase 2 — Onboard hardware integration.** Environmental, AP3216C and IMU acquisition have isolated physical evidence. Integrated environmental and optical operation has hardware evidence. Concurrent I2C2 use and remaining Phase 2 peripherals remain open.
- [ ] **Phase 3 — Wi-Fi and MQTT communication:** Not started.
- [ ] **Phase 4 — Backend and InfluxDB logging:** Not started.
- [ ] **Phase 5 — Grafana monitoring and control interface:** Not started.
- [ ] **Phase 6 - System testing and reliability:** Not started; full-system reliability and end-to-end verification remain NOT TESTED.
- [ ] **Phase 7 - Documentation and final submission:** Not started; the Step 1.9 review exists, but D1-D5 and the final submission report remain pending.

## Completed in current step

- Step 2.5E: added a separate `desksense_step2_icm20608_coldboot` environment with actual reset/startup/I2C/identity/sensor recording in a 32-entry ring. The 75 new coldboot host checks pass. All eight clean PlatformIO environments pass. The coldboot image uses 1,716 B SRAM and 20,492 B Flash. No COM5 access or upload occurred.
- Step 2.5E final hardware: the coldboot firmware upload was verified, and three operator-confirmed power cycles produced 183 complete summaries and 1,812 valid samples. Six two-dump boot records contained 42 entries and zero overflow. Capture C local evidence is 17,564 bytes and SHA-256 `0693d4590e9b7743290c68043d881f3a45eda23a8da6980d8f384d6f84964607`, differing from the supplied expectation.
- Step 2.5F: project-owner authorization was recorded for buffered startup evidence. Original and normalized capture representations were independently compared. Capture C original/local sizes are 17,642/17,564 bytes and original/normalized hashes are `f07b66f1...` / `0693d459...`. Project-level isolated-scope closure is complete; no instructor approval artifact is evidenced.
- Step 2.6B: added `desksense_step2_integrated`, a minimal FreeRTOS foundation environment with a 32 KiB isolated heap. The clean build passed before mutex integration; RAM 33,356 bytes, Flash 11,852 bytes. No sensor task, queue, I2C2 mutex, Wi-Fi, or MQTT behavior was added.
- Step 2.6C: added a non-recursive priority-inheritance I2C2 mutex wrapper and 50 host assertions. The integrated environment creates the mutex during startup. The clean integrated build passed at 33,408 bytes RAM and 13,172 bytes Flash after bounded acquisition and ISR-prevention corrections. No production sensor task or snapshot queue uses the mutex yet.
- Inspected current Git branch, status, remote, tracked files, README, and license.
- Confirmed Git 2.55.0.windows.5 and Python 3.14.0 are available.
- Confirmed VS Code 1.150.0 and PlatformIO Core 6.2.0 (`python -m platformio`); standalone `pio`/`platformio` commands are not on PATH.
- Read-only PlatformIO inventory reported `ststm32` 20.0.0, STM32CubeF4 1.28.3, and ARM GCC 1.70201.0. The custom target now builds successfully; physical target compatibility remains only partially established by user-reported Step 1.8 evidence.
- An earlier pySerial enumeration reported no available ports; later user-provided PlatformIO output and the saved capture identify COM5 as the ST-Link VCP and show diagnostic UART output.
- Reconciled the architect-reviewed summary of all eight assignment pages, including requirements, conditional items, the 100-point rubric, and D1–D5.
- Created the project documentation baseline and reconciled the R1–R7 rubric and D1–D5 deliverables.
- Reconciled HW1.1 schematic page 1–10 data: MCU, clocks, debug, software I2C, I2C2, SPI2, I/O, LCD, audio, storage, expansion, and ST-LINK.
- Created [PIN_MAPPING.md](PIN_MAPPING.md) and expanded the schematic-based hardware inventory.
- Recorded open AHT10/AHT21 and RW007 firmware/protocol uncertainties.
- Recorded Git, Python, PlatformIO, VS Code, ST platform, STM32CubeF4, GNU ARM, OpenOCD, and board-manifest audit results.
- Confirmed no upstream RT-Spark board manifest is installed; created and successfully built the project-owned HW1.1 target manifest.
- Initially no ST-LINK or COM port was detected; the later user-provided `python -m platformio device list` result verified COM5: `0483:374B`, STMicroelectronics STLink Virtual COM Port.
- Created custom board manifest `desksense_rtspark_hw11.json`, `platformio.ini`, project HAL configuration, 168 MHz clock module, and minimal `main.c`.
- Initial build validation and clean rebuild both succeeded; Flash 3168 bytes / RAM 44 bytes by PlatformIO report.
- Step 1.5 baseline evidence recorded startup, clock, and HAL symbols before FreeRTOS integration.
- Step 1.6: configured bundled FreeRTOS 10.3.1 GCC ARM_CM4F with heap_4, two fixed-period diagnostic tasks, malloc/stack/assert failure hooks, and a TIM6 HAL timebase separate from FreeRTOS SysTick.
- Step 1.6 clean rebuild passed: PlatformIO RAM 16,788 / 131,072 bytes (12.8%); Flash 7,156 / 1,048,576 bytes (0.7%); no compiler warnings.
- Step 1.6 ELF inspection confirmed SVC, PendSV, SysTick, TIM6_DAC handlers, scheduler/task creation symbols, and Cortex-M4F hard-float ABI; that step was compile-only. Limited Step 1.8 diagnostic runtime evidence is recorded separately below.
- Step 1.7: added modular active-low PF12/PF11 LED control with inactive-high preload, USART1 PA9/PA10 AF7 at 115200 8N1/no flow control, bounded polling transmit, a boot clock/version banner, periodic runtime telemetry, and fail-safe red-ON/blue-OFF signaling.
- Step 1.7: Task A remains 250 ms and 192 words; Task B remains one second and increased to 384 words for bounded formatting/UART work. Tick deltas use unsigned subtraction; heap and stack high-water values are reported in bytes.
- Hardware-independent diagnostic formatter and tick-wrap tests passed: 13 checks. Initial build and clean rebuild passed without compiler warnings. Clean PlatformIO report: RAM 17,308 / 131,072 bytes (13.2%); Flash 12,200 / 1,048,576 bytes (1.2%). ELF/BIN and ABI/handler details are in verification/evidence/phase1-step1.7-led-uart-build.txt.

- Step 1.8: the user reports that the diagnostic image was uploaded, the red/blue LEDs operated, USART1 output was captured over COM5, and a manual reset returned the board to the diagnostic startup. The raw capture is preserved at `verification/phase1-step1.8-hardware-serial.txt`; no original upload transcript or board-marking photo is present.
- Step 1.9: raw capture review found 368 records (220 consecutive records spanning 219 seconds), all with `rtDelta=1000`, `halDelta=1000`, `fault=0`, `heapFree=heapMin=13240B`, and `stackA=660B`; `stackB` was 1100B or 712B. The file-derived count differs from the supplied 320-record summary and is reported explicitly.
- Step 1.9 software verification: `python -m platformio run -e desksense_hw11` passed (RAM 17,308/131,072; flash 12,200/1,048,576); the documented GCC host test passed all 13 checks. ELF inspection confirmed ARM hard-float/VFPv4-D16 and expected startup/interrupt symbols.
- Step 1.9A: parsed the new continuity capture: 120 post-banner records from rtTick 1,000 to 120,000; no missing one-second records; RT/HAL deltas 1,000 ms; Task A/B increments +4/+1; all faults zero; heap stable at 13,240 bytes; stack high-water minima 660/712 bytes. The previous capture remains at `verification/phase1-step1.8-hardware-serial.txt`; the requested evidence-subfolder path for that older capture does not exist.

## Remaining evidence limits and later-phase work

- The PCB revision is reported as HW: V1.1 from architect-reviewed user photographs; the MCU package marking remains unreadable. The agent did not personally inspect the photographs.
- The original Phase 1 firmware upload transcript remains unavailable. The recovered Step 2.1 probe upload transcript is documented separately. LED operation was observed by the user, but precise physical LED timing was not instrument-measured.
- Clock source/status and bus frequencies are runtime-reported configuration values; independent oscillator accuracy was not measured.
- The 30-minute integrated reliability requirement belongs to Phase 6 and is not a blocker to diagnostic-foundation closure.
- Broader sensor, Wi-Fi/MQTT, backend, dashboard, and assignment acceptance criteria remain pending. No application behavior is claimed.

## Phase 2 handoff after Step 2.2C

The ready-state candidate acquired temperature and humidity at 0x38 over PE0/PE1 and resumed acquisition after the reported manual reset. Step 2.3 verified physical responses on the separate PF1/PF0 hardware I2C2 bus.



## Phase 2 Step 2.1 software implementation (historical, before hardware probe)

- Reproduced the original baseline before edits: desksense_hw11 build passed at 17,308 bytes RAM and 12,200 bytes Flash; the existing diagnostic suite passed 13 checks.
- Added an original HAL-independent software I2C core, PE0/PE1 STM32 open-drain adapter, DWT timing checks, bounded timeout and recovery reporting, mock tests, and a separately gated one-shot 0x38 probe build.
- The native software I2C suite passes 48 checks; the existing diagnostic suite still passes 13 checks. Final initial/clean builds and memory figures are recorded in verification/evidence/phase2-step2.1-soft-i2c-build.txt.
- Consulted Aosong AHT10 Technical Manual V1.1 and AHT21 Data Sheet V1.0 (May 2021). Both list 0x38, so ACK cannot distinguish models. Their initialization/power-up/CRC details differ; AHT10's cited manual also conflicts on calibration bit number. No model-specific sensor driver was selected.
- No COM port, board, upload, reset, debugger, or physical bus was accessed. Phase 2 remains in progress; Step 2.2 and sensor-driver implementation are not started.

## Phase 2 Step 2.1C hardware evidence review

- User-provided serial evidence reports `I2C_INIT=OK`, `I2C_IDLE=OK`, and one `PROBE address=0x38 ACK model=UNIDENTIFIED` through the probe configured for PE0/PE1. This is address-level communication only.
- Project architect reports that user-provided photographs show an RT-Spark Spark-1 PCB marked `HW: V1.1`, the literal additional marking `24/23`, `www.rt-thread.org`, and an installed RW007. The photographs are not in the repository and were not personally inspected; no date is inferred from `24/23`.
- The MCU package and U8 markings remain unreadable. The assignment AHT10 versus schematic AHT21 discrepancy is unresolved; no sensor driver or reading was implemented.
- The recovered original `verification/evidence/phase2-step2.1-upload.txt` records ST-LINK programming and verification, including `Verified OK`; it is identified as recovered terminal output, not a new upload.
- Reproduced on 2026-12-12: software I2C host checks 48/48; diagnostic host checks 13/13; `desksense_hw11` PASS at 17,308 RAM / 12,200 Flash; `desksense_step2_probe` PASS at 636 RAM / 11,324 Flash.
- The saved probe file was preserved. No board, COM port, USB, debugger, or upload access occurred during this review. Step 2.1C acceptance status is PASS for the defined software/address-probe scope; sensor identity, measurements, and electrical/timing characterization remain NOT TESTED and outside that closure scope.
- See `verification/PHASE2_STEP2.1_FINAL_REPORT.md` for the evidence review and Step 2.2 recommendation.

## Phase 2 Step 2.2 implementation and software verification (before the hardware test)

- Added an isolated candidate environmental diagnostic with a HAL-independent AHT sensor core and adapter over the existing software-I2C interface. The default diagnostic and address-probe environments remain separately selectable; no scheduler is started and no new FreeRTOS task or recurring allocation is introduced.
- The candidate identifies itself as AHT21_CANDIDATE / MODEL=UNCONFIRMED. It reads only when the documented candidate calibrated-ready status passes, sends no initialization/reset writes, and reports NA on errors. Exact U8 identity remains unresolved.
- Strict host verification on 2026-12-12: AHT driver/adapter 71 checks passed; existing software-I2C mock suite 48 checks passed; existing diagnostic suite 13 checks passed. Total: 132 checks, zero failures.
- Clean PlatformIO rebuilds passed for desksense_hw11 (17,308 B RAM; 12,200 B flash), desksense_step2_probe (636 B RAM; 11,324 B flash), and desksense_step2_env (764 B RAM; 12,824 B flash). Candidate image adds 128 B reported static RAM and 1,500 B flash compared with the isolated probe image. It starts no FreeRTOS tasks, so it has no added runtime task-stack/heap consumption.
- No compiler warning or error lines appeared in the captured build summaries. The whitespace check passes. Evidence: verification/evidence/phase2-step2.2-environmental-driver-build.txt.
- No board, COM/USB, debugger, upload, reset, or flash access occurred. Physical identity, readiness, readings, bus waveform, and accuracy remain NOT TESTED. Manual procedure is verification/PHASE2_STEP2.2_HARDWARE_TEST.md. This closes software implementation/validation only; Phase 2 remains open and Step 2.3 is not authorized.

## Step 2.2C closure

The response capture has 53/53 valid post-reset records. Temperature and RH peaked together at sequence 18. The separate continuity run has 62/62 valid records over 121.896 seconds. The first interval was 1,896 ms and each later interval was 2,000 ms. Three builds and all 132 host checks passed during review. The original Step 2.2 upload transcript is unavailable. Phase 2 remains in progress.

## Step 2.3 software verification

The 132 baseline checks passed before firmware changes. The final run passed all 132 existing checks and 68 new mock-HAL checks. Initial and clean builds passed for all four profiles. The three existing profiles reproduced their baseline memory use. The new probe uses 700 B SRAM and 11,212 B flash. All four ELF files retain the Cortex-M4F hard-float ABI and TIM6 handler.

The probe checks initial bus state and reports one independent result per documented address with at most two trials per address. [Software evidence](../verification/evidence/phase2-step2.3-hardware-i2c2-build.txt)

## Step 2.3C closure

The operator's post-reset capture reports initialization and idle success and three first-attempt ACKs. The 3/3 result, capture anomalies and missing original ST-LINK upload transcript are recorded in the final report. All four builds and 200 host checks passed again. Actual bus timing, peripheral identity and measurements remain open. [Step 2.3C final report](../verification/PHASE2_STEP2.3_FINAL_REPORT.md)

## Step 2.4A AP3216C software validation

The isolated `desksense_step2_ap3216c` image checks the retained timing fields, verifies continuous ALS+PS+IR mode, and polls at a nominal one-second interval. Rev 0.86 supplies provisional lux scaling. The output retains raw counts and marks invalid or unavailable values as NA. The 200 baseline checks passed before edits. Afterward, all 567 checks passed and all five images passed initial and clean builds. The AP3216C image uses 924 B SRAM and 14,872 B flash. Physical response, fitted revision, calibrated accuracy and PG13 behavior remain unverified. [Build and test evidence](../verification/evidence/phase2-step2.4-ap3216c-build.txt) · [Manual hardware procedure](../verification/PHASE2_STEP2.4_HARDWARE_TEST.md)

## Step 2.4C physical verification and closure

The historical ST-LINK upload transcript records successful verification and reset. The operator confirmed repeated shading and target motion and pressed RESET during capture. The response segment contained 64 valid records, with proximity peaks of 392 and 598 counts and a provisional light peak of 120.05 lux. The post-reset segment contained 130 valid records over 129.129 seconds. Each adjacent interval was 1,001 ms. Both segments had zero reported measurement errors or overflow. The light-response log was not saved separately. The earlier firmware transition is unexplained. All five firmware builds and 567 host checks passed again. Phase 2 remains open. [Step 2.4C final report](../verification/PHASE2_STEP2.4_FINAL_REPORT.md)

## Step 2.5A ICM20608-G software validation

The isolated `desksense_step2_icm20608` profile checks I2C2 idle, probes 0x68, and requires WHO_AM_I 0xAF before register writes. It verifies ±2 g, ±250 degrees/s and a 100 Hz filtered sensor rate, then reports at about 10 Hz. The acquisition uses a data-ready-guarded burst and preserves raw counts. The sensor event supplies the polled status flag. PG12 and the STM32 EXTI are left unconfigured.

The five baseline builds and 567 host checks passed before edits. Afterward all six initial and clean builds passed and 1,478 host checks passed, including 911 new checks. The IMU image uses 928 B SRAM and 18,228 B flash. Its reset entry, hard-float ABI and TIM6 handler were confirmed from ELF metadata. The polling image starts no scheduler. Device identity, live measurements, response and continuity remain NOT TESTED. [Build evidence](../verification/evidence/phase2-step2.5-icm20608-build.txt) · [Manual hardware test](../verification/PHASE2_STEP2.5_HARDWARE_TEST.md)

## Step 2.5 readable serial profile

Added optional `desksense_step2_icm20608_readable` output at one summary per 1,000 ms. The sensor rate stays 100 Hz and the acquisition target stays 100 ms. The report keeps within-window peaks, motion transitions and sample and read-error counts. All 1,478 existing checks and 51 reporting checks passed. Both firmware builds passed. The readable image uses 932 B static SRAM and 18,492 B flash. The rebuilt full-rate image matches its previous binary SHA-256. The physical Step 2.5 evidence procedure still uses the full-rate image. [Manual procedure](../verification/PHASE2_STEP2.5_HARDWARE_TEST.md)

## Step 2.5D I2C2 reset reliability

The existing full-rate capture contains one partial leading row and 1,298 consecutive valid records over 130.991 s. The local raw SHA-256 differs from the operator-supplied checksum, so both are recorded in the verification matrix. The evidence was preserved. The operator also reported intermittent SDA low after RESET and restoration only after removing and restoring USB power. The cause and affected target remain unknown.

Both IMU images now make a bounded startup recovery attempt when needed. Host coverage increased from 1,529 passing assertions to 1,838. All seven profiles built before and after the change. Physical reset reliability and post-recovery acquisition remain to be verified. [Recovery design](HARDWARE_I2C2_DESIGN.md#step-25d-startup-recovery) · [Manual tests](../verification/PHASE2_STEP2.5_HARDWARE_TEST.md#step-25d-cold-and-warm-reset-verification)

## Step 2.5C initial final review (before formal upload and reset evidence)

Independently verified 1,298 valid full-rate samples over 130.991 s, controlled orientation and five motion events, 20 normal powered restarts, three cold acquisition resumptions, and 134 post-fix summaries over 133 s. Each raw capture matched its supplied checksum. The corresponding evidence copies differ by serial newline normalization. The 1,838 host checks and seven firmware profiles passed. Formal Step 2.5 is PARTIAL because the programming verification transcript is missing, cold banners were missed, and reset observation lengths are short. Automatic bus clear on hardware remains INCONCLUSIVE. [Final report](../verification/PHASE2_STEP2.5_FINAL_REPORT.md)

## Step 2.5C acceptance reassessment

The original ST-LINK transcript records programming, verification and reset of the post-fix readable image. Two formal reset logs contain 24 successful powered restarts, of which 22 qualify. These 22 trials have 275 complete summaries and 2,729 valid samples. There were zero startup failures, invalid samples, communication errors or automatic bus-clear activations. Earlier short excerpts remain outside the formal count.

Cold acquisition resumed in all three existing trials. Their startup checks were outside the captures. The only remaining mandatory evidence is three cold boots from banner through identity, initialization and ten complete summaries. The Step 2.6 drivers are technically ready for integration when authorized. [Final report](../verification/PHASE2_STEP2.5_FINAL_REPORT.md)

## Step 2.6D typed snapshot IPC

Step 2.6D added typed environmental, optical and motion snapshots and three latest-value queues. Freshness is checked at read time, optical channels retain separate last-success ticks, and per-consumer motion cursors acknowledge only successful reports. The integrated image retains its foundation health task. All 2,126 host assertions and nine builds passed, including a clean integrated build at 33,424 bytes SRAM and 13,336 bytes flash. The previously reported Step 2.6C baseline was reproduced at fetched `425bc175abfd543c37e1a60151e1fce489e43e3b` before editing. All eight isolated images retained baseline memory figures. The Step 2.6D review identified the mutex's early owner-mismatch return under contention. Step 2.6E.1 corrected it. Actual priority inheritance still requires target verification. Integrated execution and IMU timing remain unverified. [Step 2.6D build and host evidence](../verification/evidence/phase2-step2.6d-snapshot-ipc-build.txt)

## Step 2.6E.1 mutex contention correction

Confirmed fetched Step 2.6D baseline `8fca8a29cd5e63e3669637e7dc105d5c8f697c9f`, with all 2,126 host assertions and nine builds reproduced. The corrected acquire path sends another task's request to FreeRTOS with its bounded wait and reserves owner mismatch for an invalid release. ISR rejection precedes task critical sections, and positive waits require a running scheduler. Host regressions passed 333 mutex assertions and 2,409 total. All nine builds and the clean integrated build passed at baseline memory sizes. Integrated 32 KiB heap and snapshot IPC are preserved. Runtime contention and priority inheritance remain open. [Step 2.6E.1 evidence](../verification/evidence/phase2-step2.6e1-mutex-contention.txt)

## Step 2.6E.2 environmental acquisition

Reproduced the fetched Step 2.6E.1 baseline `5b833866d3ac16026b0e021c8ff183e585ff284d`. The integrated environmental task now polls the candidate at 0x38 over PE0/PE1 every 2,000 ms. Its waits block in FreeRTOS, and sensor failures publish invalid snapshots for the existing health task to observe. The absolute acquisition schedule skips expired releases after overruns. The integrated health task remains the single UART owner.

The 2,409 baseline checks and 35 new task checks passed. All nine builds passed, including a clean integrated build at 33,428 B SRAM and 18,040 B flash. Actual integrated measurements, timing, heap and stack headroom and hardware contention still require target tests. [Step 2.6E.2 verification evidence](../verification/evidence/phase2-step2.6e2-environmental-task-build.txt)

## Step 2.6E.3 optical acquisition

The fetched baseline `f03753f694e8b63a56387c15996cbf1cae3599d6` passed 2,444 assertions and nine builds before editing. The integrated AP3216C task now polls hardware I2C2 every 1,000 ms, using the existing mutex, guarded register pairs and scheduler-aware waits. I2C2 startup has one owner and one bounded recovery opportunity. A startup failure leaves optical data unavailable while the environmental and health tasks continue. ALS, proximity and IR validity and freshness are independent.

All 61 new assertions and the baseline passed. Nine builds and a clean integrated rebuild passed at 33,532 B SRAM and 26,004 B flash for the integrated image. Physical timing, restart, bus recovery, priority inheritance and actual memory margins remain open. [Step 2.6E.3 evidence](../verification/evidence/phase2-step2.6e3-optical-task-build.txt)

## Step 2.6E.3A integrated hardware verification

The project owner's ST-LINK transcript verifies programming and reset of the integrated image. The serial capture has 119 consecutive health records from 1,000 to 119,000 ticks, spanning 118 seconds. There are 60 distinct valid environmental snapshots and 118 complete optical groups with repeated light and object response. The partial restart and end-of-capture records remain in the archived bytes and were excluded from measurements. No post-reset fault, communication error, deadline miss, skipped period or mutex timeout was reported.

Free and minimum-ever free heap remained 24,512 B. Post-reset environmental, optical and health stack high-water margins were 1,020, 1,464 and 1,680 B. The sole runtime I2C2 user reported 0 wait ticks, 6 total ownership ticks, and a 2-tick maximum group hold. Physical bus recovery remains inconclusive. Step 2.6E.3A is closed for this capture scope. Step 2.6E.3B now provides the separate diagnostic for target contention. [Hardware report](../verification/PHASE2_STEP2.6E3A_HARDWARE_REPORT.md)

## Step 2.6E.3B runtime mutex contention diagnostic

The Git remote head, local HEAD and origin/main matched `063d6d5da07a4b591198251b04fdb1ebb09a9d39`. The baseline reproduced 2,505 assertions and nine builds. The isolated profile now uses a separate diagnostic mutex and three notification-synchronized tasks while existing acquisition and reporting continue. All 55 new checks passed, for 2,560 total. Ten builds and two clean integrated-profile builds passed. All nine original firmware binaries match baseline. The diagnostic image uses 36,916 B SRAM and 31,468 B flash, with an estimated 3,464 B runtime heap allocation inside the current 32 KiB reserve. [Build and regression evidence](../verification/evidence/phase2-step2.6e3b-contention-build.txt)

Target evidence is recorded below. The original acceptance procedure remains available. [Manual hardware test](../verification/PHASE2_STEP2.6E3B_HARDWARE_TEST.md)

## Step 2.6E.3B hardware verification closure

ST-LINK programming and verification of the contention profile succeeded. All 200 trace events independently establish the ten functional repetitions. Ownership handoff, priority inheritance and restoration, zero-wait rejection, timed rejection at 50 ticks and retry all passed. I2C2 started idle. The 63 post-reset health records recorded continuous valid sensing with no errors or deadline misses. The 63-second uptime ends two seconds short of the procedure target. Sixteen records follow the verdict, and acceptance without repeating the test is recommended pending owner disposition and applicable instructor requirements. [Hardware report](../verification/PHASE2_STEP2.6E3B_HARDWARE_REPORT.md)

Step 2.6E.4 subsequently integrated the motion producer in software. Shared production-bus timing and 100 ms IMU deadline compliance remain target gates. [Motion plan](INTEGRATED_FIRMWARE_DESIGN.md#step-26e4-motion-acquisition-plan)

## Step 2.6E.4 integrated motion acquisition

The baseline was local commit `f16a668795e83da2a2a0dc002b7c4e2486eb96bf`, one commit ahead of fetched `origin/main` at `063d6d5da07a4b591198251b04fdb1ebb09a9d39`. The Step 2.6E.3B implementation and hardware evidence were committed locally and the owner authorized this software scope. The 63-second observation remains distinct from the original 65-second criterion.

The priority-4 ICM20608 task now uses its validated profile, coherent shared-I2C2 groups, deadline-aware waits and retries, and motion snapshot/event IPC. It runs on a 100 ms grid once initialized. Initialization failures remain visible and stay outside the periodic deadline count. The health task reports motion and advances the event cursor only after successful transmission of the captured snapshot.

All 2,560 baseline and 111 new assertions passed. Ten builds and a clean production rebuild passed. Production uses 33,552 B SRAM and 33,064 B flash with the 32 KiB heap retained. The other nine firmware binaries match baseline and the prior recorded hashes. Concurrent production I2C2 timing and motion responsiveness are still target checks. [Software evidence](../verification/evidence/phase2-step2.6e4-motion-task-build.txt) · [Step 2.6E.5 plan](INTEGRATED_FIRMWARE_DESIGN.md#step-26e5-concurrent-acquisition-verification-plan)
