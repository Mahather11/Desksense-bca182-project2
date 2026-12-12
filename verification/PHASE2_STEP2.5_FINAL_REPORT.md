# DeskSense Step 2.5C final verification report

**Decision — CLOSED for the isolated ICM20608 and coldboot-diagnostic scope under the project-owner-approved verification-method amendment.** The readable image has verified ST-LINK programming evidence, 22 powered restart trials satisfy the restart requirement, and three operator-performed cold-start trials contain complete boot records and 183 summaries. Instructor approval is not evidenced and remains separate if formal instructor-controlled acceptance applies. Automatic clearing of a genuinely stuck bus remains **INCONCLUSIVE** and is carried into Phase 6 reliability verification.

## Verification disposition

| Item | Status | Evidence and limits |
|---|---|---|
| STM32Cube/FreeRTOS build regression and bounded recovery logic | PASS | 1,838 host checks and seven builds. Recovery exercised with mocks. |
| Programming and ST-LINK verify transcript | PASS | The post-fix readable image programmed successfully, verified, and reset. See the preserved transcript. |
| Bus communication and identity register | PASS | All 24 formal powered starts report ACK at 0x68, WHO_AM_I 0xAF and successful setup. Exact physical package identity is INCONCLUSIVE. |
| Stationary raw/scaled acquisition | PASS | Full-rate sequence plus the post-fix readable stationary sequence. Preliminary screens pass. Accuracy calibration is INCONCLUSIVE. |
| Orientation, signed gyro response and derived motion | PASS for bench responsiveness | Three rest intervals show gravity redistribution. Five event assertions and return to rest are captured. The exact angles, axis-to-board mapping and per-sample threshold crossing times are INCONCLUSIVE. |
| Historical full-rate continuity | PASS | 1,298 valid consecutive samples over 130.991 seconds. |
| Historical powered reset fault | FAIL on the previous image | Five logged low-SDA startups stop before the probe. The operator reported that a USB power cycle restored acquisition. |
| Post-fix powered restart and resumption | PASS | 22 qualifying trials exceed the required 20. Two short captures are excluded. |
| Cold resumption and cold-start startup evidence | PASS for resumption, PARTIAL for startup evidence | Three operator-reported power cycles followed by acquisition. Banners and their identity checks were missed. One clipped sample is flagged. |
| Post-fix readable continuity | PASS for normal operation | 134 complete summaries over 133 seconds. The saved segment follows normal operation. |
| Physical automatic bus clear and post-clear continuity | INCONCLUSIVE | No genuine low-SDA condition or recovery activation was observed in the 24 formal post-fix resets. No fault was induced. |

## ST-LINK programming evidence

The saved upload transcript identifies `desksense_step2_icm20608_readable`, the correct ELF, and ST-LINK as the upload protocol. OpenOCD reports `Programming Finished`, `Verified OK`, and `Resetting Target`. PlatformIO reports overall `SUCCESS` in 3.355 s, with 932 B SRAM and 19,368 B flash. The original PowerShell `NativeCommandError` on the OpenOCD banner remains in the file. The later programming, verify, reset and success lines establish the outcome. [Preserved upload transcript](evidence/phase2-step2.5-post-fix-upload-readable.txt)

## Implementation and authority

The isolated STM32F407ZG IMU diagnostic uses hardware I2C2 at a 100 kHz target on PF1/PF0. Its address probe precedes the `0x75` identity read and configuration. The verified profile uses ±2 g and ±250 degrees/s with 100 Hz internal sensor output and a nominal 100 ms host acquisition target. The full-rate image records raw and scaled axes and diagnostic die temperature. The readable image groups acquisitions into 1,000 ms windows, preserving latest values and validity, within-window peaks, motion assertions and error counts. Both use the same driver and motion hysteresis. [IMU design](../documentation/ICM20608_DESIGN.md) · [Pin mapping](../documentation/PIN_MAPPING.md)

Step 2.5D handles low pins or controller BUSY at startup under one exclusive owner. It switches to GPIO open-drain, releases both lines, and clocks SDA free only while SCL can rise. There are at most nine clear clocks, a checked STOP if clocking released SDA, and a local I2C2 controller reset with HAL reinitialization. A persistent low SCL exits without issuing clear clocks. Success requires sampled high pins, HAL READY, clear BUSY, and no pending START or STOP. Failure is explicit and prevents the address probe, measurements and configuration writes. This is a startup-only diagnostic policy. [I2C2 recovery design](../documentation/HARDWARE_I2C2_DESIGN.md#step-25d-startup-recovery)

- Device identity, register format and measurement configuration follow the manufacturer register map and product specification. The product URL says v1.01 and the readable manufacturer pages are printed Rev. 1.0. [TDK InvenSense RM-000030 Rev. 1.0 §3.28](https://invensense.tdk.com/wp-content/uploads/2015/03/RM-000030-v1.0.pdf#page=21) · [TDK InvenSense DS-000081](https://product.tdk.com/system/files/dam/doc/product/sensor/mortion-inertial/imu/data_sheet/ds-000081-v1.01.pdf)
- Open-drain bus clear follows §3.1.16. STM32 GPIO, peripheral reset and BUSY semantics come from RM0090. ES0182 documents relevant controller limitations and does not identify the holder of SDA. [NXP UM10204 Rev. 7.0 §3.1.16](https://www.nxp.com/docs/en/user-guide/UM10204.pdf#page=19) · [STM32 RM0090 Rev. 21](https://www.st.com/resource/en/reference_manual/dm00031020-stm32f405-415-stm32f407-417-stm32f427-437-and-stm32f429-439-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf#page=239) · [STM32 ES0182 Rev. 19 §2.10](https://www.st.com/resource/en/errata_sheet/es0182-stm32f405407xx-and-stm32f415417xx-device-errata-stmicroelectronics.pdf#page=22)

## Historical full-rate and motion results

The full-rate file has one incomplete initial row and no startup banner. Its 1,298 complete rows run from sequence 1562 through 2859 and tick 157,966 through 288,957 ms. First to last spans 130.991 s. Adjacent timing minimum, median and maximum are 98, 101 and 110 ms, with mean 100.995374 ms over 1,297 intervals. There are zero missing or duplicate sequences, invalid measurements, communication errors, clipping flags or motion assertions. [Full-rate capture](evidence/phase2-step2.5-hardware-serial.txt)

| Stationary quantity, full-rate | Mean | Sample standard deviation |
|---|---:|---:|
| Acceleration X (g) | -0.015239 | 0.002054 |
| Acceleration Y (g) | 0.043530 | 0.001349 |
| Acceleration Z (g) | 1.024140 | 0.000932 |
| Acceleration magnitude (g) | 1.025204 | 0.000925 |
| Angular rate X (degrees/s) | -3.207965 | 0.052185 |
| Angular rate Y (degrees/s) | 0.593569 | 0.058164 |
| Angular rate Z (degrees/s) | -0.514186 | 0.027187 |
| Angular-rate magnitude (degrees/s) | 3.303391 | 0.050927 |

These means satisfy the procedure's preliminary stationary limits of 0.85–1.15 g for acceleration magnitude and at most 8 degrees/s for each absolute mean gyro axis. They are observed bias estimates from this setup. Axis calibration and external reference measurements remain open.

The motion transcript has 80 complete summaries over 79 seconds and 792 valid underlying samples. There are five `event=1` windows, 13 `motion_seen=1` windows, no invalid samples and no communications errors. `event=1` appears at 231,293, 243,293, 252,293, 256,293 and 261,293 ms. The window gyro-magnitude peak reached 99.049 degrees/s and last-sample gyro Y reached both -67.863 and +64.328 degrees/s. The following rest intervals were selected from contiguous readings with no motion seen. Their magnitudes remain close to 1 g as X reverses sign and Z changes. Motion cleared in the return-to-rest group and remained clear through the end of capture. The logs do not record the exact pose or isolated axis of each turn. [Motion response](phase2-step2.5-motion-response.txt)

| Observed rest interval (ms) | Summaries | Mean acceleration X, Y, Z (g) | Mean magnitude (g) |
|---|---:|---|---:|
| 195,293–230,293 | 36 | -0.015306, 0.034389, 1.024639 | 1.025389 |
| 234,293–241,293 | 8 | 0.483250, 0.033000, 0.883500 | 1.007875 |
| 246,293–251,293 | 6 | -0.691000, -0.040333, 0.776667 | 1.040500 |
| 263,293–274,293 | 12 | -0.015333, 0.034833, 1.026833 | 1.027250 |

## Historical reset fault and post-fix powered restarts

The local pre-fix monitor log at 18:16:02 contains five startup attempts ending with the same fault and no address probe:

```text
I2C2_IDLE=LINES_LOW scl_high=1 sda_high=0 busy=1
```

The operator reported restoration after disconnecting and reconnecting USB power. The identity of the device or circuit holding SDA remains unconfirmed. An interrupted I2C transfer during MCU reset is plausible, but no waveform identifies the source. The separate COM5 access-denied issue was resolved through Windows port ownership and is excluded from bus-failure counts. [Original failure log](../logs/device-monitor-261212-181602.log)

Each new post-banner startup showed `I2C2_INIT=OK`, `I2C2_IDLE=OK scl_high=1 sda_high=1 busy=0`, a probe ACK at 0x68, `WHO_AM_I=0xAF`, `ID_CHECK=PASS`, `SENSOR_INIT=OK`, and valid acquisition. The operator identifies these as powered physical resets. The first complete summary in each section was at 1,293 ms, and all adjacent in-trial timestamps advanced by 1,000 ms.

| Capture | Successful restarts | Qualifying trials (≥10 complete summaries) | Summaries in qualifying trials | Valid samples in qualifying trials |
|---|---:|---:|---:|---:|
| [Formal reset A](evidence/phase2-step2.5-formal-reset-a.log) | 4 | 2 | 24 | 238 |
| [Formal reset B](evidence/phase2-step2.5-formal-reset-b.log) | 20 | 20 | 251 | 2,491 |
| Combined | 24 | 22 | 275 | 2,729 |

- A's complete post-banner summary counts were **11, 13, 2, and 5**. The 2- and 5-summary trials started successfully and are excluded from acceptance counts.
- B's counts were **13, 14, 12, 10, 14, 12, 11, 11, 15, 15, 13, 13, 12, 12, 14, 12, 12, 11, 13, and 12**. One incomplete summary was omitted.
- Across all 24 restarts, the 282 complete post-banner summaries reported 2,799 valid samples. There were no startup failures, invalid samples, communication errors, or automatic bus-clear activations. Four complete pre-banner observations are excluded from all formal totals.
- The prior logs at 18:41:12, 18:43:09, and 18:45:24 document 1, 5, and 14 shorter observations, respectively. They remain historical and contribute zero trials to formal acceptance. No duplicate restart payload was counted between or within the formal captures. Named evidence copies and their original monitor logs represent the same trials.

## Cold-start acquisition

The operator reported three USB power cycles. Each local log establishes subsequent acquisition. The monitor was opened after power-on, leaving cold startup banners and the cold identity checks outside the captures.

| Trial | End tick range (ms) | Complete summaries | Span (s) | Valid | Invalid | Comm errors |
|---|---|---:|---:|---:|---:|---:|
| [1](evidence/phase2-step2.5-cold-start-1.log) | 5,292–15,292 | 11 | 10 | 109 | 0 | 0 |
| [2](evidence/phase2-step2.5-cold-start-2.log) | 5,292–16,292 | 12 | 11 | 118 | 1 | 0 |
| [3](evidence/phase2-step2.5-cold-start-3.log) | 5,292–15,292 | 11 | 10 | 109 | 0 | 0 |
| Combined | Individual runs | 34 | Individual spans | 336 | 1 | 0 |

Trial 2 records one invalid sample with `error=CLIPPED`, `bus=OK` and zero failed I2C reads. The latest measurement in that summary is valid. The report keeps separate latest-sample validity, invalid-sample counts and last acquisition error for the window.

The three files support **PASS for acquisition resumption** and **PARTIAL for cold-start capture**. Each contains at least ten complete summaries, but the monitor became available after power-on. The published procedure requires each of three cold boots to include the startup banner, idle pin and BUSY check, successful address probe, WHO_AM_I and identity check, and sensor initialization through at least ten summaries from the same boot. Warm-reset initialization cannot establish those cold-start fields.

Complete only the three outstanding cold-start captures. Keep the verified readable image installed. If a verified USART1 TX (PA9) access point and ground are available, a separately powered high-impedance logic analyzer can capture the line before target power is restored. Use a 3.3 V-compatible receive-only input, leave all drive and power leads disconnected, and decode USART1 at 115200 baud, 8N1. This avoids the onboard USB VCP enumeration gap. Save each capture from the first banner through ten or more complete summaries. If the required access point cannot be verified, leave cold-start acceptance pending until a capture setup is available. [DeskSense pin mapping](../documentation/PIN_MAPPING.md) · [UART decoding reference](https://www.saleae.com/support/protocol-analyzers/learn-digital-protocols/learn-asynchronous-serial)

## Post-fix readable continuity

The original monitor file is 35,689 bytes and the saved verification copy is 35,555 bytes. Both contain 134 complete summaries with first and last end ticks of 24,292 and 157,292 ms. All 133 adjacent intervals are exactly 1,000 ms, for a span of 133 s and zero missing or duplicate window timestamps. The summaries count 1,327 valid samples and no invalid, communication-error or clipped samples. All report `valid=1 error=NONE bus=OK`, `event=0` and `motion_seen=0`. There are 121 ten-sample windows and 13 nine-sample windows. Summary cadence is exact in the recorded tick values. The sample counts demonstrate that acquisition did not maintain exactly ten valid samples per window. [Post-fix capture](evidence/phase2-step2.5-post-fix-continuity.log)

| Latest sample quantity (134 summaries) | Minimum | Maximum | Mean | Sample standard deviation |
|---|---:|---:|---:|---:|
| Acceleration magnitude (g) | 1.024 | 1.027 | 1.025723881 | 0.000653410 |
| Angular-rate magnitude (degrees/s) | 3.318 | 3.430 | 3.351067164 | 0.015288306 |

Latest-sample mean acceleration X, Y, Z is **-0.036492537, -0.008082090, 1.025089552 g**. Mean gyro X, Y, Z is **-3.260238806, 0.563388060, -0.532216418 degrees/s**. These statistics use one visible sample per window. The 1,327 underlying samples are available only as counts and interval aggregates in this capture. The file proves post-fix normal-operation continuity at summary level. It has no recovery event linking it to a stuck-bus clear.

## Software regression

The existing Step 2.5C software regression was preserved for this hardware acceptance reassessment. The strict GCC C11 suites passed, with `-Wall -Wextra -Werror -pedantic`. Results were 13 diagnostic, 48 software I2C, 71 AHT, 377 hardware I2C2, 367 AP3216C, 911 ICM20608 and 51 reporting assertions, totaling 1,838. The seven `python -m platformio run -e <environment>` builds all succeeded. No compiler or linker warnings were found. SRAM and flash match the Step 2.5D software results.

| Environment | SRAM (bytes) | Flash (bytes) |
|---|---:|---:|
| desksense_hw11 | 17,308 | 12,200 |
| desksense_step2_probe | 636 | 11,324 |
| desksense_step2_env | 764 | 12,824 |
| desksense_step2_i2c2_probe | 700 | 11,268 |
| desksense_step2_ap3216c | 924 | 14,928 |
| desksense_step2_icm20608 | 928 | 19,104 |
| desksense_step2_icm20608_readable | 932 | 19,368 |

## Evidence manifest

SHA-256 values below cover existing raw bytes. In the five raw monitor files with supplied checksums, replacing each `CR CR LF` with `CR LF` reproduces the corresponding saved evidence file byte for byte. The raw five hashes match the supplied hashes exactly. Nothing was rewritten. The motion transcript's measurement rows also match its original monitor log. The saved motion transcript is in `verification/`. Original files under `logs/` are local monitor evidence. The two formal reset logs were found there with their supplied SHA-256 values and copied byte for byte to their named evidence paths. Either pair can reproduce the formal acceptance counts. Earlier terminal excerpts and the historical startup fault remain in their original logs.

| File | Role | Bytes | SHA-256 |
|---|---|---:|---|
| [phase2-step2.5-icm20608-build.txt](evidence/phase2-step2.5-icm20608-build.txt) | Historical Step 2.5A software evidence | 12,361 | `21e25a467cd6dec4d485d686db92ae171b5473cd5283a2c028533d953f87d3dc` |
| [phase2-step2.5-hardware-serial.txt](evidence/phase2-step2.5-hardware-serial.txt) | Full-rate continuity, normalized copy | 363,569 | `7fcf259436aa3b27660be7f06760d427c585c7116ce071c9d22a153b93e76587` |
| [phase2-step2.5-cold-start-1.log](evidence/phase2-step2.5-cold-start-1.log) | Cold start 1, normalized copy | 2,915 | `78ce9accb870aa2c32bfbc17f0abc71b758d9211cda67c8b008504146ed2c0fe` |
| [phase2-step2.5-cold-start-2.log](evidence/phase2-step2.5-cold-start-2.log) | Cold start 2, normalized copy | 3,191 | `da07108d7b83243aedc0d223dafc57bf98c643f5b87a1eb81befc11baa2f84a5` |
| [phase2-step2.5-cold-start-3.log](evidence/phase2-step2.5-cold-start-3.log) | Cold start 3, normalized copy | 2,887 | `a0aa0c86e7817992aff5383bb3fea6bdb6c9b349face02395f78e7e28853ea09` |
| [phase2-step2.5-post-fix-continuity.log](evidence/phase2-step2.5-post-fix-continuity.log) | Post-fix continuity, normalized copy | 35,555 | `615a83a371d6807d813269e2e2f2488fd9bb5c005cd41a217b5e82df0e59f8ee` |
| [phase2-step2.5-post-fix-upload-readable.txt](evidence/phase2-step2.5-post-fix-upload-readable.txt) | Readable ST-LINK programming verification, original UTF-16LE transcript | 5,358 | `b13a9339f63248d8482ed6fbf0c48cc8a3c36d3ed559baf4eb00dff7f591297a` |
| [phase2-step2.5-formal-reset-a.log](evidence/phase2-step2.5-formal-reset-a.log) | Formal reset A, exact copy of 19:14:47 | 9,921 | `2ae3881d65ec8139f878f96b0d23dad66d7c5d2d7c6aa7cdbb67d204ccb2fb20` |
| [phase2-step2.5-formal-reset-b.log](evidence/phase2-step2.5-formal-reset-b.log) | Formal reset B, exact copy of 19:15:35 | 74,745 | `0736aac9abc0cfdafb16a13c189c07b51679cc2ff252444f8febb75bfb02ae3b` |
| [Formal reset evidence A](evidence/Formal%20reset%20evidence%20A) | Alternate CRLF-normalized reset A | 9,853 | `16a97b0a02e310e5566202612091f3f182024f12cfabcbd6ff0139f158e5f0e6` |
| [Formal reset evidence B](evidence/Formal%20reset%20evidence%20B) | Alternate CRLF-normalized reset B with one interrupted-row character replaced | 74,309 | `d1aca96c5d0d476e32ab30ee3cc2654e1f9005ad2fd75ee33849af0b161ad99b` |
| [phase2-step2.5-motion-response.txt](phase2-step2.5-motion-response.txt) | Saved motion and orientation transcript | 21,741 | `3c9f7183674a135e32cfdddbc38d2988ad4b148a1938c2178848f011c1603f28` |
| [device-monitor-261212-180147.log](../logs/device-monitor-261212-180147.log) | Earlier full-rate startup, excluded from the 20 trials | 37,269 | `f826dc18d0c6e44289e46568e328f340eb971939c5c688f1bb9b93296d9479b7` |
| [device-monitor-261212-180835.log](../logs/device-monitor-261212-180835.log) | Earlier readable startup, excluded from the 20 trials | 6,212 | `38237160f76232a54b687bb6c5e77f4061d1ec7bbda330a95133a83ef86f114e` |
| [device-monitor-261212-181152.log](../logs/device-monitor-261212-181152.log) | Original monitor rows for the motion-response transcript | 21,311 | `e98e7e0f2e5d6be082e5e8ecfeb8875abf28bce879968a81255b386431f247c8` |
| [device-monitor-261212-181602.log](../logs/device-monitor-261212-181602.log) | Five historical SDA-low startup failures | 6,428 | `0050f28926383fe131c6512a90695ee52a5162381b36c577763d9dfce35955c0` |
| [device-monitor-261212-182417.log](../logs/device-monitor-261212-182417.log) | Original full-rate continuity, supplied digest | 364,868 | `c916749ea229e6217e49f5b382a8c0869f47ac372293571ee7f8146c4b7bfa57` |
| [device-monitor-261212-184112.log](../logs/device-monitor-261212-184112.log) | One powered restart | 5,297 | `5dba7df4320254764d23fce0e6aed483d545ea404c599e5183f17d0b58518352` |
| [device-monitor-261212-184309.log](../logs/device-monitor-261212-184309.log) | Five powered restarts | 8,283 | `5d2c49774f64b117c8bfe30cfe5e42d5ceb062bfdbe8b066947b94e460e9d649` |
| [device-monitor-261212-184524.log](../logs/device-monitor-261212-184524.log) | Fourteen powered restarts | 27,230 | `fb8cebc4251d694bb0d4994318ae6bd7f63a69aca410597bd8f554faf83afa77` |
| [device-monitor-261212-185126.log](../logs/device-monitor-261212-185126.log) | Original cold start 1, supplied digest | 2,926 | `12246c7665613d707aa0b9c42fbb456375e428c5cb231438e6a54efde9b741fe` |
| [device-monitor-261212-185230.log](../logs/device-monitor-261212-185230.log) | Original cold start 2, supplied digest | 3,203 | `9a8c1a7a95c5d8edcca984fe66c5104b4c8ac1d3ebf25e01a74a9fbec4190599` |
| [device-monitor-261212-185321.log](../logs/device-monitor-261212-185321.log) | Original cold start 3, supplied digest | 2,898 | `b44374f3b63147f3ff631022b6a3f65af5e466d6ed0375d3ef9d2a8c18a0aba9` |
| [device-monitor-261212-185555.log](../logs/device-monitor-261212-185555.log) | Original post-fix continuity, supplied digest | 35,689 | `d69fda914e201e598845c70bcb7612782056ec3ecaf668fe8c164cdc48994925` |
| [device-monitor-261212-191447.log](../logs/device-monitor-261212-191447.log) | Original formal reset A | 9,921 | `2ae3881d65ec8139f878f96b0d23dad66d7c5d2d7c6aa7cdbb67d204ccb2fb20` |
| [device-monitor-261212-191535.log](../logs/device-monitor-261212-191535.log) | Original formal reset B | 74,745 | `0736aac9abc0cfdafb16a13c189c07b51679cc2ff252444f8febb75bfb02ae3b` |

For comparison, replacing `CR CR LF` with `CR LF` in memory gives these alternate representations. Normalization leaves the startup and measurement records identical. The saved copies retain the original bytes and supplied hashes.

| Capture | CRLF-normalized bytes | CRLF-normalized SHA-256 (comparison only) |
|---|---:|---|
| Formal reset A | 9,853 | `16a97b0a02e310e5566202612091f3f182024f12cfabcbd6ff0139f158e5f0e6` |
| Formal reset B | 74,311 | `1b02ce6c8d8841efad57876a5ffd3d1894dbd25baaa38bc56448e3feb26d8e13` |

The separately saved alternate copy A matches the comparison CRLF representation. Alternate copy B has the same 20 startup sections and all 251 complete post-banner summaries byte for byte. After line-ending normalization, its only difference is a space in place of a three-byte replacement character where an incomplete summary runs into a startup banner. That fragment is outside the complete summary count. Both alternate files are preserved and add zero independent trials.

Earlier Step 2.5 software evidence, source/test/configuration bytes, and all original captures were preserved. `git diff --check` passed and the Git index was unchanged.

## Closure and remaining work

Programming, isolated sensor operation, normal powered reset, acquisition continuity, and the three buffered cold-start captures meet the project-level isolated implementation criteria. The earlier cold-start files remain historical evidence of acquisition resumption but do not contain startup banners. All previously met tests remain credited. The live-capture amendment is project-owner-approved; formal instructor-controlled closure remains separate only if applicable. [Published cold-start procedure](PHASE2_STEP2.5_HARDWARE_TEST.md#step-25d-cold-and-warm-reset-verification)

Physical automatic bus clear and post-clear continuity remain open for Phase 6 integrated reliability. Preserve evidence if the failure recurs spontaneously. The exact cause of low SDA, fitted package marking, calibrated accuracy, measured bus timing, PG12 behavior and concurrent ownership remain unresolved verification items. The later recovery validation is tracked separately from the cold-start evidence gap.

The standalone drivers are technically ready for Step 2.6 integration work once the owner authorizes it. Formal isolated-scope Step 2.5 closure is complete under project-owner authorization; instructor-controlled formal acceptance remains separate if applicable. The [planning handoff](../documentation/PROJECT_HANDOFF.md#step-26-planning-handoff) covers FreeRTOS scheduling, stack budgets, snapshot IPC, validity and serialized I2C2.

## Step 2.5E final hardware acceptance review

The coldboot image was programmed with ST-LINK and the retained upload transcript reports programming finished, verification OK, target reset, and overall success in 3.978 s. The build reports 1,716 bytes SRAM and 20,492 bytes Flash. The PlatformIO NativeCommandError banner is preserved as diagnostic output; it was not used to negate the later successful lines.

Three cold-start trial captures contain 183 complete summaries and 1,812 valid samples:

| Capture | Summaries | Duration | Valid | Invalid | Communication errors | Dumps | Overflow |
|---|---:|---:|---:|---:|---:|---:|---:|
| A | 57 | 56 s | 564 | 0 | 0 | 2 | 0 |
| B | 64 | 63 s | 634 | 0 | 0 | 2 | 0 |
| C | 62 | 61 s | 614 | 0 | 0 | 2 | 0 |
| Combined | 183 | Individual durations | 1,812 | 0 | 0 | 6 | 0 |

Each capture has complete one-second reporting cadence. Window counts reproduced from the actual Capture C file are 56 ten-sample windows and six nine-sample windows, totaling 614 valid samples. The previously supplied 54/8 wording is not reproduced by the actual file. Capture C local evidence is 17,564 bytes with SHA-256 `0693d4590e9b7743290c68043d881f3a45eda23a8da6980d8f384d6f84964607`. Independent normalization of the original 17,642-byte CR CR LF representation yields a 17,564-byte file and the same local SHA-256. The original and normalized hashes are retained below; neither original nor normalized evidence is rewritten.

Capture C latest-sample statistics are:

- Acceleration magnitude range: 1.025–1.027 g.
- Mean acceleration magnitude: 1.026016129 g.
- Gyroscope magnitude range: 3.258–3.411 degrees/s.
- Mean gyroscope magnitude: 3.330629032 degrees/s.

All six retrievals contain the same seven entries:

| Stage | Tick ms | d0 | d1 | d2 | Meaning |
|---|---:|---:|---:|---:|---|
| RESET_CAUSE | 0 | 1 | 0 | 0 | PIN reset flag set; POR/PDR, software, watchdog and low-power flags absent from d0 |
| I2C_INIT | 10 | 0 | 0 | 0 | I2C initialization returned HW_I2C2_OK |
| I2C_IDLE | 124 | 1 | 1 | 0 | SCL high, SDA high, no BUSY |
| ADDRESS_PROBE | 126 | 104 | 1 | 0 | Address 0x68, one attempted probe, OK |
| WHO_AM_I | 280 | 175 | 175 | 0 | Raw 0xAF and expected 0xAF |
| ID_CHECK | 280 | 175 | 175 | 0 | Matching ID and expected ID |
| SENSOR_READY | 289 | 2 | 250 | 100 | ±2 g, ±250 degrees/s, 100 Hz/poll metadata |

Reset-cause d0=1 means the STM32 PINRST reset flag was set. It does not distinguish all possible power/reset histories, and an NRST/pin reset can occur for reasons other than an operator USB power cycle. The separate operator report confirms power cycling for captures A and B and the same procedure for C, but that operator evidence is not firmware reset-cause proof. The record is an authentic boot-generated observation rather than a replayed or fabricated result.

The ring initializes on every boot and is populated only from actual reset flags and startup operations. Failures after ring initialization remain recordable. HAL initialization or system-clock failure occurring before ring initialization is not captured by this implementation.

### Final software regression and evidence

Strict host suites passed 1,913 assertions:

- Diagnostic status: 13
- Software I2C: 48
- AHT: 71
- Hardware I2C2: 377
- AP3216C: 367
- ICM20608: 911
- ICM20608 reporting: 51
- Coldboot ring: 75

All eight PlatformIO environments built successfully. Memory values were unchanged from the prior matrix except the separate coldboot environment.

| Environment | SRAM (bytes) | Flash (bytes) |
|---|---:|---:|
| desksense_hw11 | 17,308 | 12,200 |
| desksense_step2_probe | 636 | 11,324 |
| desksense_step2_env | 764 | 12,824 |
| desksense_step2_i2c2_probe | 700 | 11,268 |
| desksense_step2_ap3216c | 924 | 14,928 |
| desksense_step2_icm20608 | 928 | 19,104 |
| desksense_step2_icm20608_readable | 932 | 19,368 |
| desksense_step2_icm20608_coldboot | 1,716 | 20,492 |

No compiler/linker warnings were observed in the successful builds. `git diff --check` passed. No firmware or test source was modified during this review.

### Acceptance amendment decision

The live capture criterion remains an explicit project verification requirement. It is not an identified separate instructor rubric requirement.

A justified amendment is proposed:

> An authentic, timestamped boot record generated by the flashed diagnostic may be accepted as evidence of startup/I2C/sensor initialization when it is retrieved from the same boot, contains all required stages and reset/identity/sensor results, and is accompanied by at least ten complete one-second summaries from the same trial.

Proposed conditions:

1. The project team approves the substitution or addition of buffered evidence.
2. The instructor approves the amendment if formal acceptance is instructor-controlled. No instructor approval is evidenced in the repository.
3. The evidence identifies whether it was live UART, boot-buffer retrieval, or both.
4. Each cold trial has operator-confirmed power cycling.
5. The coldboot record is not rewritten or normalized.
6. Sensor summaries demonstrate no missing reporting windows and valid acquisition.
7. The reset-cause limitation is disclosed.

The project owner has authorized the project-level verification-method amendment permitting authentic boot-generated buffered startup records. Formal isolated-scope Step 2.5 is **CLOSED** under that authorization. No instructor approval artifact is evidenced; if formal submission is instructor-controlled, instructor-facing closure remains pending separate approval. This review does not fabricate or infer instructor approval.

### Step 2.5E evidence manifest

| File | Original size | Original SHA-256 | Local size | Local/normalized SHA-256 |
|---|---:|---|---:|---|
| `phase2-step2.5e-coldboot-software.txt` | 2,444 | `4452705fc90a7b3394dc676ef4bfd5524ecfc77287fdbbd08143b47f27f26832` | 2,444 | `4452705fc90a7b3394dc676ef4bfd5524ecfc77287fdbbd08143b47f27f26832` |
| `phase2-step2.5e-coldboot-upload.txt` | 5,360 | `da8fc807c5049f05f9040fdc8502575a9863ac806e27bfdcc76f3ff3bb8611ca` | 5,360 | `da8fc807c5049f05f9040fdc8502575a9863ac806e27bfdcc76f3ff3bb8611ca` |
| `phase2-step2.5e-buffered-capture-a.log` | 16,319 | `4169466c741379d55cd78ad2aaaac182f9f9d75e01ec78a10fea567fd835d5c6` | 16,246 | `c3f0b02f4863c07c92cf177a823d50a72cd3cfc589adb72ff561f9272ab04bec` |
| `phase2-step2.5e-buffered-capture-b.log` | 18,172 | `4d5d86636ea930c3b93535e5fbf3fe86f5867b8fd3d416335a226605de59f4bc` | 18,092 | `43a1178b36526cff08155372589108bad35d6618afaab2bc680c43eacd273f42` |
| `phase2-step2.5e-buffered-capture-c.log` | 17,642 | `f07b66f1efeb372e6f26b0dc7ded58043a6956b21d5e91e523ba80f36988b805` | 17,564 | `0693d4590e9b7743290c68043d881f3a45eda23a8da6980d8f384d6f84964607` |

Replacing CR CR LF with CR LF independently reproduced each local/normalized file byte-for-byte and hash. The original CR CR LF evidence remains preserved in `logs/device-monitor-261212-194831.log`, `195243.log`, and `200007.log`. It is not overwritten.

Technical implementation readiness is **PASS** for the isolated ICM20608 and coldboot diagnostic scopes. Formal isolated-scope closure is **CLOSED** under project-owner authorization; instructor-controlled formal closure remains PENDING only if instructor approval is applicable and not evidenced. Physical automatic I2C2 recovery remains INCONCLUSIVE.

## Step 2.5E coldboot diagnostic assessment

The live startup sequence is an explicit project verification requirement from the published Step 2.5D procedure, not an explicit instructor rubric requirement. The isolated boot-record profile is appropriate as an evidence addendum because it observes and stores actual initialization results immediately during startup.

The `desksense_step2_icm20608_coldboot` profile was compiled and software-validated. It uses no startup delay, records reset and startup stages in a 32-entry ring, and repeats a labeled `BOOT_GENERATED_NOT_LIVE` retrieval every 30 seconds after the first sensor-ready dump.

Buffered evidence does not substitute for a live UART capture until project acceptance explicitly approves it. A real physical boot record must still show the boot-generated entries and at least ten valid one-second summaries for each of three cold trials.
