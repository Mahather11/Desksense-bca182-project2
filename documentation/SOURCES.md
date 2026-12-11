# Sources and dependency acknowledgments

Record authoritative sources and adopted dependency details here. Prefer official manufacturer/course documentation and verify the license of every adopted software dependency. A source mentioned as pending is not evidence that it has been obtained or read. No packages were installed for this documentation task.

## Source register

| Source / dependency | Version or revision | Official URL / location | License / terms | Reason for use | Status |
|---|---|---|---|---|---|
| Architect-reviewed `BCA182 - Project 2.pdf` summary | Supplied reconciliation summary, eight pages | Pasted source supplied by the project architect; PDF intentionally not stored in the repository | Instructor-provided course material; terms UNVERIFIED | Current requirements baseline, exact page mapping, rubric, and five deliverables | **VERIFIED SUMMARY; PDF not personally inspected by agent** |
| RT-Spark Spark-1 board manual / schematic / BOM | Exact revision UNVERIFIED | To be supplied/located from official RT-Spark manufacturer source | Record terms when obtained | Verify board revision, fitted modules, buses, pins, electrical constraints | **PENDING** |
| STM32F407ZGT6 official datasheet/reference manual | Revision UNVERIFIED | Obtain from official STMicroelectronics source | Record terms/source details when obtained | Verify MCU capabilities, peripherals, electrical constraints, and clocking | **PENDING** |
| AHT10 official datasheet | Revision UNVERIFIED | Obtain from official AHT manufacturer source | Record terms/source details when obtained | Verify measurement behavior and interface | **PENDING** |
| AP3216C official datasheet | Revision UNVERIFIED | Obtain from official sensor manufacturer source | Record terms/source details when obtained | Verify light/proximity behavior and interface | **PENDING** |
| ICM20608 official datasheet | Revision UNVERIFIED | Obtain from official sensor manufacturer source | Record terms/source details when obtained | Verify inertial measurement behavior and interface | **PENDING** |
| STM32Cube HAL/LL | Version UNVERIFIED; not selected/installed | Official STMicroelectronics source to be recorded | License/terms to be reviewed before adoption | Required MCU hardware abstraction/low-level support | **PLANNED; not installed** |
| FreeRTOS kernel and STM32F407 portable layer | Version/port UNVERIFIED; not selected/installed | Official FreeRTOS source to be recorded | License to be reviewed before adoption | Required real-time scheduling and target port | **PLANNED; not installed** |
| PlatformIO Core / VS Code extension | PlatformIO Core 6.2.0; VS Code 1.150.0; extension version UNVERIFIED | Official PlatformIO source to be recorded | License/terms to be recorded | Required development environment | Core works via `python -m platformio`; global packages inventoried; board-target compatibility unverified |
| MQTT broker/client dependencies | Not selected | To be chosen after architecture approval | Record exact license and version before adoption | Bidirectional telemetry and control | **NOT SELECTED / not installed** |
| InfluxDB and ingestion dependencies | Not selected | Official source to be recorded | Record exact license and version before adoption | Time-series persistence | **NOT SELECTED / not installed** |
| Grafana | Not selected/version not verified | Official source to be recorded | Record exact license and version before adoption | Current and historical monitoring | **NOT SELECTED / not installed** |

## Dependency policy

Before adding a dependency, record its official source, exact version, license, compatibility with STM32F407/PlatformIO/FreeRTOS as applicable, and reason for use. Prefer maintained, appropriately licensed components. Do not claim a dependency is installed based solely on a Python module's presence. Keep credentials and local environment values out of version control; `.gitignore` excludes common local secret files.

## External-source record template

For each source or dependency added, record: name; manufacturer/project; exact model/version/revision; official URL; date accessed; license/terms; compatibility evidence; reason for use; and affected requirement IDs.
