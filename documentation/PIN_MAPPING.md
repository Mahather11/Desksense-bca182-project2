# Authoritative DeskSense schematic pin mapping

**Status:** Primarily SCHEMATIC-DOCUMENTED. This document is based on the architect-reviewed `RT-Spark-schematic-HW1.1.pdf`, HW1.1, dated June 10, 2023. User-provided serial output reports an ACK at 0x38 through the probe configured for PE0/PE1; this is address-level bus evidence, not independent pin continuity or waveform measurement. Mapping not supplied by the schematic reference is `UNVERIFIED`.

## MCU clocks and debug interfaces

| Function | Pin / value | Interface | Notes | Evidence class |
|---|---|---|---|---|
| MCU | STM32F407ZGT6 | Main MCU | PCB revision HW: V1.1 reported; MCU marking unreadable | SCHEMATIC-DOCUMENTED |
| Main supply | 3.3 V | Power | USB input 5 V; board power chain pending physical test | SCHEMATIC-DOCUMENTED |
| HSE | 8 MHz | Crystal | Clock configuration not yet validated | SCHEMATIC-DOCUMENTED |
| LSE | 32.768 kHz | Crystal | RTC/backup behavior pending | SCHEMATIC-DOCUMENTED |
| SWDIO | PA13 | SWD | ST-LINK V2.1 STM32F103CBT6 | SCHEMATIC-DOCUMENTED |
| SWCLK | PA14 | SWD | ST-LINK V2.1 | SCHEMATIC-DOCUMENTED |
| NRST | NRST | Hardware reset | Dedicated reset button | SCHEMATIC-DOCUMENTED |
| USART1 TX | PA9 | UART | Candidate serial diagnostics | SCHEMATIC-DOCUMENTED |
| USART1 RX | PA10 | UART | Candidate serial diagnostics | SCHEMATIC-DOCUMENTED |

## Software I2C

| Function | Pin | 7-bit I2C address | Future HAL address | Status |
|---|---|---:|---:|---|
| Environmental I2C SCL | PE0 | 0x38, 7-bit if U8 is confirmed | HAL 8-bit address = `0x70` if address `0x38` is confirmed | SCHEMATIC-DOCUMENTED; user-provided configured probe ACK |
| Environmental I2C SDA | PE1 | 0x38, 7-bit if U8 is confirmed | HAL 8-bit address = `0x70` | SCHEMATIC-DOCUMENTED; user-provided configured probe ACK |

U8 is labeled AHT21 on the schematic, while the assignment requires AHT10. External pull-ups are shown. The user-provided probe capture reports an address ACK at 0x38 on the configured PE0/PE1 bus; exact pin continuity, sensor identity, and communication compatibility remain pending physical confirmation. Do not select or assume the final driver.

For HAL I2C addresses, STM32 HAL APIs generally expect the 7-bit address shifted left by one. The exact Cube/HAL API and address mode must be confirmed against the selected HAL version. Address `0x38` therefore corresponds to candidate 8-bit write address `0x70` before runtime verification.

## Hardware I2C2

ST DS8626 Rev 12 Table 9 confirms the MCU alternate-function assignment. The board routing and device addresses below are schematic-derived. The isolated probe uses the onboard pull-ups and a 100 kHz target. Step 2.3C recorded a physical ACK at each listed address. Exact device identities and PG12/PG13 behavior remain unverified. [Physical evidence](../verification/PHASE2_STEP2.3_FINAL_REPORT.md) [I2C2 design](HARDWARE_I2C2_DESIGN.md)

| Function | Pin | 7-bit address | Shared bus member | Interrupt |
|---|---|---:|---|---|
| I2C2 SCL | PF1 | AF4 open-drain | Shared | - |
| I2C2 SDA | PF0 | AF4 open-drain | Shared | - |
| AP3216C | PF1/PF0 | 0x1E (HAL 0x3C) | I2C2 | PG13 (untested in Step 2.4C) |
| ICM20608-G | PF1/PF0 | 0x68 (HAL 0xD0) | I2C2 | PG12 (STM32 interrupt unconfigured in Step 2.5A) |
| ES8388 | PF1/PF0 | 0x10 | I2C2 | Interrupt not supplied |

Step 2.5A uses only PF1/PF0 to poll the ICM20608-G candidate. The sensor's data-ready event supplies the status bit read over I2C. The diagnostic leaves STM32 PG12 and EXTI unconfigured. [Driver design](ICM20608_DESIGN.md)

I2C2 is a shared resource. A future implementation must use a mutex or equivalent serialized bus-owner policy for all I2C2 transactions. A 7-bit address must be shifted left once for HAL 8-bit addressing only after confirming the selected HAL API.

## SPI2 and chip selects

| Function | Pin | Resource | Polarity / status |
|---|---|---|---|
| SPI2 SCK | PB13 | RW007 and W25Q128 | Shared |
| SPI2 MISO | PC2 | RW007 and W25Q128 | Shared |
| SPI2 MOSI | PC3 | RW007 and W25Q128 | Shared |
| RW007 CS | PF10 | RW007 chip select | Mutually exclusive; level convention requires device/driver validation |
| RW007 interrupt/busy | PG11 | Module status | Verification pending |
| RW007 reset/nRST | PG15 | Module reset | Connected to module nRST |
| W25Q128 CS | PB12 | SPI Flash chip select | Mutually exclusive; level convention requires driver validation |

Only one SPI2 peripheral slave may be selected at a time. A mutex must protect SPI2 clock/data transactions, and CS ownership must be serialized. RW007 boot-selection and multiplexed boot/SPI signals must be validated before selecting transport or timing. The installed RW007 firmware version and protocol are unknown.

## Local indicators

| Function | Pin | Polarity | Proposed safe behavior |
|---|---|---|---|
| Red LED | PF12 | Active LOW | Default OFF (drive inactive/high) |
| Blue LED | PF11 | Active LOW | Default OFF (drive inactive/high) |
| Buzzer | PB0 | Transistor-controlled; active level/polarity not supplied | Default OFF/low unless a bounded safe pulse is verified |

No independent discrete green LED mapping is established by the schematic. No green LED should be fabricated or assumed.

## Buttons

| Function | Pin | Polarity | Proposed use |
|---|---|---|---|
| UP | PC5 | Active LOW | Local control; debouncing required |
| DOWN | PC1 | Active LOW | Local control; debouncing required |
| LEFT | PC0 | Active LOW | Local control; debouncing required |
| RIGHT | PC4 | Active LOW | Local control; debouncing required |
| Reset | NRST | Dedicated hardware reset | Hardware reset |

Future local input handling must use a documented debounce period and sample policy. The current control priority remains provisional until implemented and tested.

## LCD

| Function | Pin | FSMC signal |
|---|---|---|
| LCD D0 | PD14 | FSMC data D0 |
| LCD D1 | PD15 | FSMC data D1 |
| LCD D2 | PD0 | FSMC data D2 |
| LCD D3 | PD1 | FSMC data D3 |
| LCD D4 | PE7 | FSMC data D4 |
| LCD D5 | PE8 | FSMC data D5 |
| LCD D6 | PE9 | FSMC data D6 |
| LCD D7 | PE10 | FSMC data D7 |
| Chip select | PG10 | FSMC_NE3 |
| Data/command | PD13 | FSMC_A18 |
| Read | PD4 | FSMC_NOE |
| Write | PD5 | FSMC_NWE |
| Backlight | PF9 | GPIO/output pending verification |
| Reset | PD3 | Reset polarity pending verification |
| Tearing effect | PD6 | Input/signal pending verification |

LCD controller: ST7789V3, 240 x 240, FSMC 8-bit parallel. FSMC timing and actual reset/backlight polarity remain unverified.

## LED matrix

| Function | Pin | Device / polarity |
|---|---|---|
| Enable | PF2 | Active LOW buffer enable |
| Data | PA7 | SK6805 serial data |

PA7 is a potential shared alternate-function pin. Any SPI1 or other peripheral use must be disabled or explicitly resolved before LED-matrix data use. SK6805 protocol/timing and fitted device count remain subject to verification.

## Audio

| Function | Pin | Interface |
|---|---|---|
| I2C2 SCL/SDA | PF1/PF0 | ES8388 control |
| ES8388 I2C address | 0x10, 7-bit | Candidate HAL write address `0x20` |
| I2S3 MCK | PC7 | I2S3 master clock |
| I2S3 SCK | PB3 | I2S3 bit clock |
| I2S3 SD | PB5 | I2S3 serial data |
| I2S3 extended SD | PB4 | I2S3 extended serial data |
| I2S3 WS | PA15 | I2S3 word select |

The onboard microphone and output circuitry are documented by the schematic. Fitted audio support remains to be assessed physically.

## IR

| Function | Pin | Status |
|---|---|---|
| IR transmitter | PB1 | GPIO/timer candidate; carrier and driver level unverified |
| IR receiver | PF8 | GPIO/timer/interrupt candidate; protocol and decoder unverified |

## RTC

| Function | Mapping | Status |
|---|---|---|
| RTC clock | 32.768 kHz LSE crystal | LSE fitted/clock behavior pending physical confirmation |
| RTC backup | Not supplied by the architect-reviewed prompt | UNVERIFIED |

## Storage

| Function | Pin / interface | Notes |
|---|---|---|
| SPI Flash CS | PB12 | SPI2 shared with RW007 |
| SPI2 shared bus | PB13/PC2/PC3 | Must be mutually exclusive and mutex-protected |
| microSD D0 | PC8 | SDIO |
| microSD D1 | PC9 | SDIO |
| microSD D2 | PC10 | SDIO |
| microSD D3 | PC11 | SDIO |
| microSD clock | PC12 | SDIO |
| microSD command | PD2 | SDIO |
| microSD card detect | PF3 | Polarity and socket fitting pending |

## Additional communication interfaces

| Interface | Known mapping | Status |
|---|---|---|
| CAN | Not supplied in the architect-reviewed prompt | UNVERIFIED; page 9 source verification pending |
| RS485 | Not supplied in the architect-reviewed prompt | UNVERIFIED; page 9 source verification pending |
| USB device | Not supplied in the architect-reviewed prompt | UNVERIFIED; page 2/9/10 source verification pending |
| PMOD connectors | Pin mappings not supplied | UNVERIFIED |
| Raspberry Pi-compatible expansion connector | Pin mappings not supplied | UNVERIFIED |

## Possible pin conflicts and shared peripherals

1. SPI2 is shared by RW007 and W25Q128. PB13/PC2/PC3 must be owned by exactly one transaction at a time; PF10 and PB12 must remain mutually exclusive.
2. I2C2 is shared by AP3216C, ICM20608-G, and ES8388. PF0/PF1 need serialized access and a documented bus timeout/recovery policy.
3. PA7 is LED-matrix data and may overlap alternate peripheral functions. It requires alternate-function and peripheral-conflict analysis before use.
4. USART1 PA9/PA10 and ST-LINK virtual serial routes require verification; PA9/PA10 must not conflict with unrelated UART use.
5. SPI2 and LCD or LED-matrix peripheral choices must not change alternate-function ownership unexpectedly.


## Phase 2 Step 2.1 software state

The software adapter now configures only the schematic-documented PE0 (SCL) and PE1 (SDA) as GPIO open-drain outputs with GPIO_NOPULL, using the schematic external pull-ups. It preloads both pins released before output mode; writing SET releases an open-drain line and does not drive high. These are SOFTWARE-VERIFIED source/configuration choices only. Physical pin routing, pull-up rail, idle levels, waveform timing, and ACK remain PHYSICAL-CONFIRMATION-PENDING. TIM6 and FreeRTOS SysTick assignments are unchanged.

Step 2.4C verified physical polling acquisition at `0x1E` on this I2C2 bus. PG13 is still a schematic-derived interrupt mapping. [Hardware evidence](../verification/PHASE2_STEP2.4_FINAL_REPORT.md)
