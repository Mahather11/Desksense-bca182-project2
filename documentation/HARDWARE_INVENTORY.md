# Hardware inventory

**Source basis:** Architect-reviewed hardware data from `RT-Spark-schematic-HW1.1.pdf`, dated June 10, 2023, schematic revision HW1.1. The drawing author is StackYuan, organization RT-Thread. The agent did not personally inspect the PDF.

**Status rule:** Schematic mappings remain **SCHEMATIC-DOCUMENTED**. Architect-reviewed user photographs report the physical PCB as RT-Spark Spark-1 HW: V1.1; the agent did not personally inspect those images. A user-provided Step 2.1C serial capture reports an address ACK at 0x38 through the configured PE0/PE1 probe. This does not independently verify MCU marking, U8 identity, pin continuity, bus waveform, or sensor readings. Other items remain **PHYSICAL-CONFIRMATION-PENDING** unless specifically noted.

## Core MCU and debugging

| Component | MCU peripheral / interface | GPIO mapping | Polarity / configuration | Shared resources | Proposed DeskSense application | Source page | Schematic status | Physical status | Known uncertainties | Planned test procedure |
|---|---|---|---|---|---|---|---|---|---|---|
| STM32F407ZGT6 MCU | Cortex-M4 STM32 core | MCU package pins as mapped below | 3.3 V main supply | All peripherals | Main sensing, FreeRTOS, MQTT control platform | 1, 3 | SCHEMATIC-DOCUMENTED | PCB HW: V1.1 reported from architect-reviewed photographs; MCU marking unreadable | Exact MCU marking, operating clocks, memory configuration, and debugger firmware | Identify MCU marking and verify clocks/reset/debug operation |
| HSE oscillator | External high-speed clock | 8 MHz crystal | HSE | MCU clocks | System clock source | 1, 3 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Actual Cube/PlatformIO clock configuration remains to be validated | Measure/verify startup clock and compare configured HSE |
| LSE oscillator | External low-speed clock | 32.768 kHz crystal | LSE | RTC candidate | RTC/timekeeping | 1, 3 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | RTC fitting and backup behavior require physical/schematic follow-up | Verify RTC presence and LSE start/accuracy |
| USB input supply | USB power | 5 V input | 5 V to board power chain | USB/ST-LINK/USB device interfaces | Power and potential host connection | 2 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Power sequencing and USB enumeration subject to verification | Inspect supply rails and enumerate USB functions |
| ST-LINK V2.1 | STM32F103CBT6 debugger | SWDIO PA13; SWCLK PA14; NRST; USART1 TX PA9; RX PA10 | SWD, 3.3 V logic | MCU debug/programming and serial diagnostic path | Build upload, debug, and USART1 diagnostics | 10 | SCHEMATIC-DOCUMENTED | Recovered original Step 2.1 transcript records successful ST-LINK programming and verify; no new upload occurred during this review | COM5 was used for the probe serial capture; no unique debugger serial number is recorded; MCU marking remains unreadable | Preserve the recovered transcript and separately confirm MCU marking if possible |

## Mandatory environmental, inertial, and network hardware

| Component | MCU peripheral / interface | GPIO mapping | Polarity / configuration | Shared resources | Proposed DeskSense application | Source page | Schematic status | Physical status | Known uncertainties | Planned test procedure |
|---|---|---|---|---|---|---|---|---|---|---|
| Temperature/humidity sensor discrepancy | U8 labeled AHT21 in schematic; assignment requires AHT10 | Software I2C | SDA PE1; SCL PE0; address 0x38, 7-bit; pull-ups shown | Separate software I2C bus | Assignment-required temperature/humidity only after physical model/protocol compatibility is confirmed | 4 | SCHEMATIC-DOCUMENTED | Address ACK in Step 2.1 and physical ready-state temperature/humidity acquisition in Step 2.2C | Physical part identity, accuracy, waveform and pull-up resistance remain unresolved | Obtain a legible U8 marking or authoritative board part record |
| AP3216C | I2C2 | SCL PF1; SDA PF0; interrupt PG13 | Address 0x1E, 7-bit | I2C2 shared with ICM20608 and ES8388 | Light and proximity measurement | 4 | SCHEMATIC-DOCUMENTED | Address 0x1E ACK in Step 2.3C. Step 2.4C verified isolated ALS, PS and IR acquisition, preliminary response and continuity. Exact part identity remains open. | PG13 remains deferred. Rev 0.86 lux is provisional | Characterize calibration and interrupt behavior in a later test |
| ICM20608-G | I2C2 | SCL PF1; SDA PF0; interrupt PG12 | Address 0x68, 7-bit | I2C2 shared with AP3216C and ES8388 | Acceleration, gyroscope, meaningful motion event | 4 | SCHEMATIC-DOCUMENTED | Address 0x68 ACK and WHO_AM_I 0xAF are captured. Isolated six-axis readings and bench motion response are verified. Fitted package marking and physical stuck-bus recovery remain unconfirmed. | ±2 g, ±250 degrees/s and 100 Hz sensor output are the configured profile. Axis orientation, calibration and event thresholds need hardware characterization. | Exercise stationary and controlled motion; verify axes and derived event |
| ES8388 audio codec | I2C2, I2S3 | I2C address 0x10, 7-bit; MCK PC7; SCK PB3; SD PB5; extended SD PB4; WS PA15 | Digital audio I2C/I2S | I2C2 shared bus; I2S3 | Onboard microphone and audio output availability | 7 | SCHEMATIC-DOCUMENTED | Address 0x10 ACK in Step 2.3C. Exact part identity pending. | Fitted audio implementation, microphone/output behavior, I2S route and assignment scope need physical confirmation | Verify I2C codec, fitted microphone/output, and one local audio path before scoped integration |
| RW007 Wi-Fi module | SPI2, GPIO | SCK PB13; MISO PC2; MOSI PC3; CS PF10; interrupt/busy PG11; reset PG15/nRST | SPI2 slave select PF10 | SPI2 shared with W25Q128; PG15 reset | MQTT network telemetry and control | 8 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Installed firmware version, boot-selection sequence, transport protocol, CS timing and bus recovery are unknown | Detect module, confirm boot sequence, run isolated shared-bus test, then MQTT transport |

## Local input, feedback, and output hardware

| Component | MCU peripheral / interface | GPIO mapping | Polarity / configuration | Shared resources | Proposed DeskSense application | Source page | Schematic status | Physical status | Known uncertainties | Planned test procedure |
|---|---|---|---|---|---|---|---|---|---|---|
| Red LED | GPIO | PF12 | Active LOW; Step 1.7 configures OFF before output mode | None identified | Status and safe remote/local control output | 4 | SCHEMATIC-DOCUMENTED | USER-REPORTED visible operation; cadence not measured | Electrical current/brightness limits remain unmeasured; toggle cadence is not instrumented | Follow-up: instrument OFF/ON polarity and 250 ms cadence |
| Blue LED | GPIO | PF11 | Active LOW; Step 1.7 configures OFF before output mode | None identified | Status and feedback output | 4 | SCHEMATIC-DOCUMENTED | USER-REPORTED visible operation; timing and physical marking unrecorded | No independent discrete green LED GPIO is established; toggle cadence is not instrumented | Follow-up: instrument polarity and 1000 ms cadence |
| UP button | GPIO input | PC5 | Active LOW | Input matrix? no mapping conflict established | Local control input | 4 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Pull configuration, debounce, and repeated press behavior | Test pull, press/release, bounce count, and priority behavior |
| DOWN button | GPIO input | PC1 | Active LOW | none identified | Local control input | 4 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Pull, debounce, and repeat behavior | Test pull, press/release, bounce and priority |
| LEFT button | GPIO input | PC0 | Active LOW | none identified | Local control input | 4 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Pull, debounce, and repeat behavior | Test pull, press/release, bounce and priority |
| RIGHT button | GPIO input | PC4 | Active LOW | none identified | Local control input | 4 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Pull, debounce, and repeat behavior | Test pull, press/release, bounce and priority |
| Reset button | NRST | Hardware reset | Dedicated reset | NRST | System reset | 3, 10 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Reset return and boot/reset reason behavior | Confirm reset to known startup state and observe reset reason |
| Buzzer | GPIO output | PB0 | Transistor-controlled; active level not stated | TIMER/PWM candidate possible | Audible feedback; scope only if electrically verified | 4 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Active level, driver requirements, PWM/TIMER, duty and safe duration are unspecified | Measure output behavior and test a bounded audible pulse |
| LED matrix enable | GPIO | PF2 | Active LOW buffer enable | LED matrix | Enable SK6805 data chain | 4 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Matrix protocol/timing and fitted device count | Verify enable polarity and controlled one-device update |
| LED matrix data | GPIO or timer alternate function | PA7 | SK6805 serial data | PA7 shared potential with SPI1 MOSI or other alternate use | Status/feedback display | 4 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Exact SK6805 protocol/timing and all alternate functions on PA7 | Verify PA7 mode conflict before use |
| IR transmitter | GPIO/timer | PB1 | Polarity/driver level unverified | Timer candidate | Optional IR output | 4 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Carrier, driver polarity, protocol, and fitted usefulness | Test known low-risk pulse only after electrical confirmation |
| IR receiver | GPIO/timer/external interrupt | PF8 | Polarity/decoder unverified | Timer/interrupt candidate | Optional local IR input | 4 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Carrier/decoder and protocol unknown | Test pulse decoding with a known remote after source confirmation |

## Display and storage

| Component | MCU peripheral / interface | GPIO mapping | Polarity / configuration | Shared resources | Proposed DeskSense application | Source page | Schematic status | Physical status | Known uncertainties | Planned test procedure |
|---|---|---|---|---|---|---|---|---|---|---|
| LCD | ST7789V3; 240 x 240; FSMC 8-bit | PG10 FSMC_NE3; PD13 FSMC_A18; PD14 D0; PD15 D1; PD0 D2; PD1 D3; PE7 D4; PE8 D5; PE9 D6; PE10 D7; PD4 NOE; PD5 NWE | D/C PD13; read NOE PD4; write NWE PD5; reset PD3 active level unverified; backlight PF9; tearing PD6 | FSMC bank, LCD data and control signals | Local status/detailed dashboard | 6 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Backlight and reset polarity, FSMC timing, display driver variant details | Bring up reset/backlight, write known solid colors, verify 240 x 240 frame and tearing signal |
| W25Q128 SPI Flash | SPI2 | SCK PB13; MISO PC2; MOSI PC3; CS PB12 | SPI slave select | SPI2 shared with RW007; mutually exclusive CS | Configuration or local storage if tested | 5 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Capacity/size class, bus timing, current use, in-circuit write safety | Enumerate JEDEC ID and perform controlled erase/read/write test only after bus policy |
| microSD | SDIO | D0 PC8; D1 PC9; D2 PC10; D3 PC11; CLK PC12; CMD PD2; card detect PF3 | SDIO 4-bit; detect polarity unverified | SDIO bus | Optional local evidence/logging | 5 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | Card detection polarity, voltage, clocking, socket/card fitting | Detect card, enumerate SDIO, perform bounded FATFS read/write test |

## Additional communication and audio interfaces

| Component/interface | MCU peripheral / interface | GPIO mapping | Polarity / configuration | Shared resources | Proposed DeskSense application | Source page | Schematic status | Physical status | Known uncertainties | Planned test procedure |
|---|---|---|---|---|---|---|---|---|---|---|
| CAN | CAN peripheral | Mapping pending source verification | Electrical transceiver/termination details pending | CAN bus | Optional external integration | 9 | UNVERIFIED | PHYSICAL-CONFIRMATION-PENDING | Pins, transceiver presence, termination and CAN version unknown | Verify schematic page 9 and fitted hardware before CAN test |
| RS485 | UART/UART-like plus direction control | Mapping pending source verification | Differential transceiver and direction pin unknown | RS485 network | Optional external integration | 9 | UNVERIFIED | PHYSICAL-CONFIRMATION-PENDING | Pins, transceiver, baud/terminations unknown | Verify source and board fitting, then perform isolated loopback |
| USB device | USB OTG/USB peripheral | Mapping pending source verification | 5 V input supply; enumeration details pending | USB input/ST-LINK may be separate | Optional serial/host integration | 2, 9, 10 | UNVERIFIED | PHYSICAL-CONFIRMATION-PENDING | USB data pins, connector, enumeration role and device stack unknown | Detect enumeration and verify only supported USB role |
| PMOD connectors | Expansion | Pin mappings pending source verification | Connector voltage/board I/O details unknown | Expansion I/O | Optional external peripherals | 9 | UNVERIFIED | PHYSICAL-CONFIRMATION-PENDING | Exact connector numbers and voltages unknown | Trace connector labels and measure no load before connecting |
| Raspberry Pi-compatible expansion connector | Expansion header | Pin mappings pending source verification | Voltage and GPIO compatibility unknown | Expansion I/O | Optional compatible external module | 9 | UNVERIFIED | PHYSICAL-CONFIRMATION-PENDING | Compatibility is not established; do not assume voltage or pinout | Compare official connector pinout and fitted voltage |
| RTC | RTC peripheral; external crystal shown | 32.768 kHz LSE | Backup/reset behavior unverified | MCU RTC/LSE | Timestamp or local timekeeping | 1, 3 | SCHEMATIC-DOCUMENTED | PHYSICAL-CONFIRMATION-PENDING | RTC backup battery/domain and actual fitting unknown | Verify LSE start, set/read RTC, reset and backup behavior |
| USART1 diagnostics | USART1 | TX PA9; RX PA10; AF7 | Step 1.7: 115200 baud, 8N1, no flow control, polling TX bounded to 384 bytes/50 ms | ST-LINK virtual COM candidate | Startup clock/version banner and one-second FreeRTOS telemetry | 3, 10 | SCHEMATIC-DOCUMENTED; AF7 verified in STM32F407 datasheet | USER-REPORTED capture; SWD/board marking pending | Captured USART1 output is user-provided; physical timing accuracy and electrical measurements remain unverified | Capture is present; follow up on exact board marking and original upload/SWD record |

## Assignment-mandated fitted-sensor disposition

- AHT10/AHT21 remains an open part-identification item. The assignment names AHT10 and schematic U8 is labeled AHT21. Physical acquisition passed for the calibrated-ready candidate path on PE0/PE1 at 0x38.
- The AP3216C candidate passed isolated polling acquisition and preliminary response. The ICM20608-G candidate has captured address ACK, a matching device register ID and verified isolated acquisition and motion. Exact package marking, calibration and physical bus-clear execution remain open.
- ES8388 microphone/audio circuitry is fitted in the schematic. It is not silently excluded. DeskSense integration scope depends on physical verification and whether it qualifies as the assignment's all-fitted-sensors requirement. A conservative exclusion requires actual board/fitting evidence and a documented technical justification.
## Firmware resource reservations

- TIM6 is reserved by the compile-only Step 1.6/1.7 firmware for the 1 ms STM32 HAL timebase. Its prescaler is derived from PCLK1, ARR is 999, and the IRQ is configured at priority 15. FreeRTOS separately owns SysTick; Step 1.7 reports both tick counters without changing either timebase.
- TIM6 has no PWM output channels and must not be selected for a future buzzer or IR carrier. Any future timer/PWM use must be assigned to another available timer after checking MCU and board-level resource conflicts.
- This is a software reservation based on the STM32F407 target configuration. Timer operation and physical-board compatibility have not been tested.

## Step 1.8 diagnostic evidence note

The user reports visible red/blue LED operation and USART1 output through the COM5 virtual COM port. The new continuity capture confirms one startup banner and 120 consecutive one-second diagnostic records; it does not measure physical LED timing. Red PF12 active-low at 250 ms and blue PF11 active-low at 1000 ms are firmware configuration, not instrumented LED measurements. The exact board revision and MCU package marking remain unrecorded. See `verification/PHASE1_FINAL_REPORT.md`.


## Phase 2 Step 2.1 software disposition

A project-owned software I2C protocol core and isolated address-only probe target only U8's schematic-documented PE0/PE1 bus and address 0x38. The user-provided serial capture reports one address ACK. Architect-reviewed user photographs report PCB HW: V1.1, but the agent did not inspect them and MCU/U8 markings remain unreadable. The ACK does not identify the sensor or establish measurements; no driver is selected.

## Phase 2 Step 2.2 environmental sensor disposition

Both operator captures report I2C initialization, bus idle, calibrated readiness and measured temperature and relative humidity. The environmental capture contained 53 consecutive valid post-banner records and the continuity capture contained 62. Model-specific initialization and measurement accuracy remain unverified. [Hardware report](../verification/PHASE2_STEP2.2_FINAL_REPORT.md)

## Step 2.3 I2C2 verification status

Step 2.3C verified logical idle and one ACK at each of 0x1E, 0x68 and 0x10 using PF1 SCL and PF0 SDA as AF4 open-drain at a 100 kHz target. PG13 and PG12 remain schematic-derived interrupt mappings. Measurements, device identities, electrical timing and pull-up resistance remain unverified. [Physical probe report](../verification/PHASE2_STEP2.3_FINAL_REPORT.md)
