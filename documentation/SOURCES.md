# Sources and dependency acknowledgments

Record authoritative sources and adopted dependency details here. Prefer official manufacturer/course documentation and preserve each source license notice. No packages were installed for Steps 1.6-1.7; FreeRTOS and HAL sources are used from the locally installed STM32CubeF4 framework package.

## Source register

| Source / dependency | Version or revision | Official URL / location | License / terms | Reason for use | Status |
|---|---|---|---|---|---|
| Architect-reviewed `BCA182 - Project 2.pdf` summary | Supplied reconciliation summary, eight pages | Pasted source supplied by the project architect; PDF intentionally not stored in the repository | Instructor-provided course material; terms UNVERIFIED | Current requirements baseline, exact page mapping, rubric, and five deliverables | **VERIFIED SUMMARY; PDF not personally inspected by agent** |
| `RT-Spark-schematic-HW1.1.pdf` | HW1.1; drawing dated June 10, 2023; 10 pages | Architect-reviewed schematic reference supplied to this task; schematic intentionally not stored in the repository | Author: StackYuan; organization: RT-Thread; redistribution license UNVERIFIED | MCU, clocks, buses, fitted hardware, GPIO mappings, memory, LCD, audio, Wi-Fi, expansion, and debugger inventory | **SCHEMATIC-DOCUMENTED; PDF not personally inspected by agent** |
| PlatformIO Core | 6.2.0 | Locally installed executable package; official source is platformio.org | License/terms for PlatformIO Core; exact package license should be verified when adopted | Project build orchestration | **VERIFIED LOCALLY; desksense_hw11 build verified** |
| ST STM32 PlatformIO platform | 20.0.0, Apache-2.0 for package metadata | Installed locally under `.platformio/platforms/ststm32`; repository metadata in package platform.json | Apache-2.0 | STM32 board manifests, build integration, ST-Link/OpenOCD support | **VERIFIED LOCALLY** |
| STM32CubeF4 framework | 1.28.3 | Locally installed under .platformio/packages/framework-stm32cubef4 | ST/third-party components carry component-specific license terms; preserve each source notice and review redistribution terms before bundling | CMSIS, startup, HAL, linker, and bundled FreeRTOS sources | **BUILD INPUT; no package copied into repository** |
| ARM GNU Toolchain | 1.70201.0; package metadata GPL-2.0-or-later | Locally installed under `.platformio/packages/toolchain-gccarmnoneeabi` | GPL-2.0-or-later package metadata | ARM Cortex-M compilation, assembly, and linking | **VERIFIED LOCALLY** |
| OpenOCD | 3.1200.7 | Locally installed under `.platformio/packages/tool-openocd` | Component license to be verified for final source acknowledgment | Future ST-LINK/debug probing | **VERIFIED LOCALLY; no device detected** |
| Bundled FreeRTOS kernel and GCC ARM_CM4F port | V10.3.1 | Middlewares/Third_Party/FreeRTOS/Source in STM32CubeF4 1.28.3; upstream https://www.freertos.org/ | MIT license grant and notice conditions appear in bundled kernel source headers; not vendored | tasks.c, queue.c, list.c, portable/GCC/ARM_CM4F/port.c, portable/MemMang/heap_4 for compile-only diagnostic tasks | **COMPILED; runtime not verified** |
| RT-Spark Spark-1 board manual / schematic / BOM | Exact revision UNVERIFIED | To be supplied/located from official RT-Spark manufacturer source | Record terms when obtained | Verify board revision, fitted modules, buses, pins, electrical constraints | **PENDING** |
| STM32F407ZGT6 official datasheet/reference manual | Revision UNVERIFIED | Obtain from official STMicroelectronics source | Record terms/source details when obtained | Verify MCU capabilities, peripherals, electrical constraints, and clocking | **PENDING** |
| AHT10 official datasheet | Revision UNVERIFIED | Obtain from official AHT manufacturer source | Record terms/source details when obtained | Verify measurement behavior and interface | **PENDING** |
| AP3216C official datasheet | Revision UNVERIFIED | Obtain from official sensor manufacturer source | Record terms/source details when obtained | Verify light/proximity behavior and interface | **PENDING** |
| ICM20608-G manufacturer documentation | RM-000030 Rev. 1.0 and DS-000081 pages printed Rev. 1.0 | TDK InvenSense | Manufacturer references. No PDFs redistributed. | Identity, range, rate, startup and read path | Consulted for Step 2.5A. See reference details below. |
| STM32CubeF4 HAL | 1.28.3 | Drivers/STM32F4xx_HAL_Driver in STM32CubeF4 package | STMicroelectronics component terms; template source retains copyright and license-file attribution. Review component terms before redistribution | HAL initialization, RCC, GPIO, USART1 polling, TIM timebase, CMSIS/startup, and linker build | **COMPILED; no package copied** |
| STM32F407xx datasheet | DS8626 Rev 12 | https://www.st.com/resource/en/datasheet/stm32f407ze.pdf (pin alternate-function tables, pp. 57, 64) | STMicroelectronics document; reference only, not redistributed | Confirms PA9 USART1_TX, PA10 USART1_RX, and AF7 USART assignment used by Step 1.7 | **PIN/AF CONFIGURATION VERIFIED FROM OFFICIAL DATASHEET; board wiring still untested** |
| HAL TIM timebase adaptation | STM32CubeF4 1.28.3 template, copyright 2017 STMicroelectronics | Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_timebase_tim_template.c in local framework package | ST notice preserved in src/hal_timebase_tim.c; governed by framework component LICENSE file | Project-owned TIM6 1 ms HAL timebase, separate from FreeRTOS SysTick | **COMPILED; hardware timer behavior not tested** |
| PlatformIO Core / VS Code extension | PlatformIO Core 6.2.0; VS Code 1.150.0; extension version UNVERIFIED | Official PlatformIO source to be recorded | License/terms to be recorded | Required development environment | Core works via `python -m platformio`; global packages inventoried; board-target compatibility unverified |
| MQTT broker/client dependencies | Not selected | To be chosen after architecture approval | Record exact license and version before adoption | Bidirectional telemetry and control | **NOT SELECTED / not installed** |
| InfluxDB and ingestion dependencies | Not selected | Official source to be recorded | Record exact license and version before adoption | Time-series persistence | **NOT SELECTED / not installed** |
| Grafana | Not selected/version not verified | Official source to be recorded | Record exact license and version before adoption | Current and historical monitoring | **NOT SELECTED / not installed** |

## RT-Spark schematic page index

The following page index is recorded from the architect-reviewed HW1.1 schematic summary:

| Page | Reconciled schematic area |
|---|---|
| 1 | System architecture |
| 2 | Power distribution |
| 3 | STM32F407 peripheral mapping |
| 4 | Onboard devices |
| 5 | Memory configuration |
| 6 | FSMC LCD |
| 7 | Audio codec |
| 8 | RW007 Wi-Fi |
| 9 | Expansion interfaces |
| 10 | ST-LINK debugger |

The schematic redistribution license is not established. The PDF is excluded from Git.

## Dependency policy

Before adding a dependency, record its official source, exact version, license, compatibility with STM32F407/PlatformIO/FreeRTOS as applicable, and reason for use. Prefer maintained, appropriately licensed components. Do not claim a dependency is installed based solely on a Python module's presence. Keep credentials and local environment values out of version control; `.gitignore` excludes common local secret files.

## External-source record template

For each source or dependency added, record: name; manufacturer/project; exact model/version/revision; official URL; date accessed; license/terms; compatibility evidence; reason for use; and affected requirement IDs.


## Step 2.1 technical references

| Source | Version/revision | Official URL | Terms | Use and status |
|---|---|---|---|---|
| Aosong AHT10 Technical Manual | V1.1 | https://www.aosong.com/userfiles/files/media/aht10%E8%A7%84%E6%A0%BC%E4%B9%A6v1_1%EF%BC%8820191015%EF%BC%89.pdf | Manufacturer technical reference; document redistribution terms not assessed; not copied | Protocol comparison, address, timing, status, conversion, reset. Its calibration-bit inconsistency remains unresolved; Step 2.2 therefore does not apply AHT10-specific initialization. |
| Aosong AHT21 Data Sheet | V1.0, May 2021 | https://www.aosong.com/userfiles/files/media/Data%20Sheet%20AHT21.pdf | Manufacturer technical reference; document redistribution terms not assessed; not copied | Candidate-ready mask, startup/measurement timing, six-byte response, optional CRC, and conversion. Its procedure references vendor sample code for unready-state register values; those values are intentionally not guessed. |
| ST RM0090 Reference Manual | Revision UNVERIFIED | https://www.st.com/resource/en/reference_manual/rm0090-stm32f407-advanced-armbased-32bit-mcus-stmicroelectronics.pdf | ST technical reference; not copied | STM32F407 Cortex-M4/DWT cycle-counter reference for the bounded timer adapter. |
| ARM DWT cycle counter article | Page version UNVERIFIED | https://support.arm.com/documentation/ka001406/1-0 | ARM technical reference; not copied | Supports elapsed-cycle timing using DWT CYCCNT on Cortex-M3/M4. |

The Step 2.1 software I2C core and STM32 adapter are original project code, not a third-party library. No packages were installed and no framework sources were copied or modified.

## Step 2.2 reference and implementation note

| Source | Version/revision and access | Official URL | Terms and use | Relevance/limit |
|---|---|---|---|---|
| RT-Thread Studio STM32F407 Spark SDK environmental sensor example | Repository main branch, reviewed 2026-12-12; mutable branch, exact reviewed commit not established | https://github.com/RT-Thread-Studio/sdk-bsp-stm32f407-spark/tree/main/projects/03_driver_temp_humi | Project reference only; no source code copied | README describes an RT-Thread AHT10 package as compatible with AHT21 and notes the board example; this is not manufacturer identity evidence and does not replace exact U8 marking/BOM verification. |

The Step 2.2 driver and its software-I2C adapter are original project code. The SDK example was consulted as contextual board evidence only. No external source code, sample program, PDF, or dependency was copied into the repository. Reference documents and board SDK were checked on 2026-12-12; the SDK link targets a floating main branch, so the precise revision cannot be reproduced from that URL alone.

## Step 2.3 I2C2 references

| Document | Revision and relevant sections | Use |
|---|---|---|
| [ST STM32F405/407 datasheet DS8626](https://www.st.com/resource/en/datasheet/stm32f407zg.pdf) | Rev 12, Table 9 and §6.3.19 | PF1 I2C2_SCL and PF0 I2C2_SDA on AF4, standard-mode support. |
| [ST STM32F407 reference manual RM0090](https://www.st.com/resource/en/reference_manual/rm0090-stm32f407-advanced-armbased-32bit-mcus-stmicroelectronics.pdf#page=875) | Rev 21 copy, Chapter 27, §27.3.4 and §§27.6.2, 27.6.5–27.6.8 | Control clock frequency, CCR, TRISE, BUSY and error flags. |
| [ST device errata ES0182](https://www.st.com/resource/en/errata_sheet/dm00037591.pdf#page=22) | Rev 19, §§2.10.1 and 2.10.3 | Spurious BERR in controller mode and START after a misplaced STOP. |
| [ST STM32CubeF4](https://github.com/STMicroelectronics/STM32CubeF4/tree/v1.28.3) | v1.28.3 as installed by PlatformIO, HAL I2C source and header | Readiness and blocking data function behavior, shifted addresses, timeout and error classification. |
| [Lite-On AP3216C datasheet](https://dtsheet.com/doc/949392/liteon-ap3216c) | Rev 0.80, pp. 7 and 10, manufacturer document mirrored by a third party | SCL/SDA timing and fixed seven-bit 0x1E. |
| [TDK InvenSense ICM-20608-G datasheet DS-000081](https://invensense.tdk.com/wp-content/uploads/2015/03/DS-000081-v1.01.pdf#page=25) | Rev 1.0 printed on the document, §§3.3.3 and 6.2 | AD0 selects 0x68 or 0x69. The schematic-derived probe uses 0x68. |
| [Everest Semiconductor ES8388 datasheet](https://www.alldatasheet.com/html-pdf/1132934/EVEREST/ES8388/3821/11/ES8388.html) | Rev 5.0, July 2018, §5 two-wire timing, Tables 3–4, manufacturer document mirrored by a third party | Address field 001000 plus the select bit yields 0x10 or 0x11. The board documentation specifies 0x10. |

These references establish MCU functions and manufacturer address conventions. Board-specific routing comes from the project's architect-reviewed HW1.1 schematic mapping. Source documents were consulted as references without adding PDFs to Git.

## Step 2.4A AP3216C references

| Source | Revision and pages | Use |
|---|---|---|
| [Lite-On Semiconductor AP3216C](https://dtsheet.com/doc/949392/liteon-ap3216c) | Rev 0.80, pp. 9–19 | Compare addressing, registers, latch order and ALS scales. |
| [Lite-On Semiconductor AP3216C](https://openhacks.com/uploadsproductos/datasheet_my.pdf#page=18) · [readable mirror](https://device.report/m/5d492369365e9a621a41055004c360e24a3001a5571a1fa9be7908b76c0d3b2c) | Rev 0.86, pp. 4, 9–27 | Stabilization, probe address, combined register reads, mode timing, channel encodings, interrupt semantics and the selected provisional ALS profile. |
| [RT-Thread Studio RT-Spark board SDK AP3216C example](https://github.com/RT-Thread-Studio/sdk-bsp-stm32f407-spark/tree/main/projects/03_driver_als_ps) | Main branch, hardware description, exact revision not pinned | Corroborates board PF1/PF0/PG13 mapping. This project reuses its own STM32Cube HAL I2C2 code. |

The driver, polling diagnostic, and mocks are original project code. The datasheets were consulted via public mirrors. The documented scale discrepancy and fitted-part limits are in the [AP3216C design](AP3216C_DESIGN.md).

## Step 2.5A ICM20608-G references

- [TDK InvenSense RM-000030 Rev. 1.0](https://invensense.tdk.com/wp-content/uploads/2015/03/RM-000030-v1.0.pdf) covers the register map, filters, divider, interrupt status, power controls and identity.
- [TDK InvenSense DS-000081](https://product.tdk.com/system/files/dam/doc/product/sensor/mortion-inertial/imu/data_sheet/ds-000081-v1.01.pdf) covers interface, startup timing, scales and bias. The URL says `v1.01`. The pages inspected are printed Rev. 1.0. [Readable copy of the specifications](https://pdf.elecfans.com/TDK/ICM-20608-G.html)
- [RT-Spark BSP index](https://github.com/RT-Thread-Studio/sdk-bsp-stm32f407-spark) identifies an ICM20608 board example. DeskSense uses its project pin mapping and original STM32Cube code. No BSP implementation is redistributed. [Cited sections and design decisions](ICM20608_DESIGN.md)
