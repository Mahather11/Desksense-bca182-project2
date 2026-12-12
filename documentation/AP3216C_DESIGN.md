# AP3216C ambient light and proximity diagnostic

## Scope

The candidate combines an ambient light ADC with an IR emitter and detector for reflective proximity sensing. It shares hardware I2C2 with ICM20608-G and ES8388. The board mapping is PF1 SCL and PF0 SDA, AF4 open-drain through existing pull-ups, with a 100 kHz target. The Step 2.3 capture verified the address ACK at seven-bit `0x1E`. The HAL wrapper shifts it once to `0x3C`. PG13 is the schematic-derived interrupt pin and is unused by this polling profile.

The manufacturer register maps reviewed here document no dedicated device ID or revision register. The datasheet's protocol diagram labels the address byte “Slave ID”. The fitted part and its measurement behavior remain to be verified. The official board SDK's example corroborates PF1/PF0 and PG13, though it selects software I2C. DeskSense uses its already verified hardware I2C2 configuration. [Board SDK hardware description](https://github.com/RT-Thread-Studio/sdk-bsp-stm32f407-spark/tree/main/projects/03_driver_als_ps)

## Datasheets and conversion policy

Lite-On Semiconductor Rev 0.80 and Rev 0.86 are 31-page manufacturer documents. The references below use printed page numbers. Their ALS range descriptions and resolutions differ. The driver uses only the Rev 0.86 published per-count table for its estimate.

| ALS range code | Rev 0.80 range, lux / lux per count | Rev 0.86 range, lux / lux per count |
|---|---:|---:|
| 0 | 23,360 / 0.36 | 20,661 / 0.35 |
| 1 | 5,840 / 0.089 | 5,162 / 0.0788 |
| 2 | 1,460 / 0.022 | 1,291 / 0.0197 |
| 3 | 365 / 0.0056 | 323 / 0.0049 |

The table is from p. 18 of each revision. There is also an internal Rev 0.86 discrepancy for range 0. Its stated 0.35 lux/count would yield 22,937.25 lux at 65,535 counts, exceeding its stated 20,661 lux range. The diagnostic explicitly labels its estimate `REV086_PROVISIONAL`. It uses the published resolution in integer units of 0.0001 lux and keeps the raw count for analysis. It requires unity calibration (`0x19 = 0x40`) without rewriting the chip's calibration. A non-unity factor or full-scale ALS result yields `lux=NA`. Four printed decimal places expose the arithmetic. Physical precision and reference meter accuracy remain unverified. [Rev 0.80](https://dtsheet.com/doc/949392/liteon-ap3216c) · [Rev 0.86 manufacturer document](https://device.report/m/5d492369365e9a621a41055004c360e24a3001a5571a1fa9be7908b76c0d3b2c) · [Rev 0.86 PDF mirror](https://openhacks.com/uploadsproductos/datasheet_my.pdf#page=18)

## Registers and decoding

| Register(s) | Rev 0.86 pages | Meaning and selected behavior |
|---|---|---|
| `0x00` | 12–15 | Mode in bits 2:0. Modes 0–3 are power-down, continuous ALS, continuous PS+IR, and combined continuous. Mode 4 resets registers after about 10 ms. Modes 5–7 are single-shot ALS, PS+IR, and combined. The driver uses only 0 and 3 and reads back the mode. Writes zero the reserved bits. |
| `0x01`, `0x02` | 12, 15 | Interrupt status bits 0/1 are ALS/PS threshold events. In auto-clear mode the documented data reads clear matching status. In software-clear mode the status bits are write-one-to-clear. The polling driver does not use these threshold events as a data-ready signal or write either register. |
| `0x0A`, `0x0B` | 16 | IR ADC is `(high << 2) \| (low & 0x03)`. Low bit 7 is overflow and bits 6:2 are reserved. |
| `0x0C`, `0x0D` | 16–17 | ALS ADC is `(high << 8) \| low`. Raw maximum is reported with `als_full_scale=1` and an unavailable lux estimate. |
| `0x0E`, `0x0F` | 17 | PS ADC is `((high & 0x3F) << 4) \| (low & 0x0F)`. Bit 7 is the threshold-based object flag and bit 6 is IR overflow in both bytes. Low bits 5:4 are reserved. Overflow in either byte invalidates PS and its object flag. Disagreeing object flags yield an invalid PS response. |
| `0x10`, `0x19` | 18–19 | ALS range uses bits 5:4 of `0x10`. Bits 3:0 are interrupt persistence and bits 7:6 are reserved. `0x19` is an eight-bit window-loss factor with units of 1/64 and unity at `0x40`. The diagnostic reads and retains both settings. |
| `0x20`–`0x24`, `0x28`–`0x2D` | 20–27 | PS integration, gain, LED drive, interrupt mode, mean time, wait time, calibration and thresholds. The diagnostic checks the integration nibble of `0x20`, bits 1:0 of `0x23`, and bits 5:0 of `0x24` for the default timing fields. It retains the LED, gain, calibration, interrupt and threshold settings. |

Each lower data byte latches its high partner according to the manufacturer. Each command sets the register pointer and reads one byte using the documented combined format on pp. 9–10, so the implementation does not depend on auto-increment. The separate-transaction sequence stays under one bus owner. Each pair is coherent for its channel. The channels can originate from different alternating integration cycles. PS ADC is reported in counts. The object flag reflects the device's stored threshold configuration and is diagnostic only.

## Startup, timing and errors

1. Initialize clocks, TIM6, USART1 and I2C2 using the existing board code. Wait 20 ms before accessing the sensor, exceeding the stabilization interval greater than 10 ms shown on Rev 0.86 p. 4. Confirm logical idle and make one address-only probe.
2. Read the system mode, ALS range and calibration, and PS timing fields. Accept the default integration fields for this profile. Preserve the configured ALS range, which defaults to 0. If the part is already in mode 3 after an MCU reset, retain it. Otherwise select power-down when needed, then mode 3, verifying each write. There is one initialization sequence and no automatic replay of mode writes. The documented software reset is unused so it cannot reset the stored settings.
3. Default PS and ALS integration times are typically 12.5 ms and 100 ms, respectively, for a 112.5 ms combined cycle without added PS waiting, per pp. 13–14 and 24–25. The driver waits 200 ms after verified mode selection or readback, then polls at a nominal 1,000 ms cadence. Each poll checks the continuous mode before reading samples. Mode loss invalidates all channels until a new diagnostic initialization.
4. The STM32 adapter gives STOP time to clear with a one-millisecond HAL delay before each register transaction. Register transfers reuse the 20 ms data timeout and HAL's internal BUSY limits. The single readiness trial uses a 10 ms HAL timeout argument. Each data pair gets at most two attempts, with a 5 ms delay before relatching the low byte for a transient BUSY, TIMEOUT, or NACK. Initialization and the per-poll mode check make one attempt per operation. Interrupts and the TIM6 tick must remain enabled.
5. Channel flags distinguish transport errors, invalid configuration or response, and overflow. IR and PS each use the overflow bit associated with their own latched sample. ALS raw validity is separate from availability of a lux estimate. A successful zero reading is valid. An invalid channel is printed as `NA`. Freshness depends on the observed mode and elapsed conversion time. The threshold interrupt status does not prove that individual samples are new.

The single diagnostic caller serializes the I2C2 register sequence. A later shared design needs exclusive ownership through each lower/high pair and bounded ownership at the HAL boundary. The diagnostic uses the existing bus idle checks and does not add bus recovery. It starts no FreeRTOS scheduler or sensor tasks. Step 2.4C verified acquisition, preliminary response and manual reset recovery. Electrical timing, calibrated accuracy, fitted-part identity and interrupt behavior remain open. [Hardware report](../verification/PHASE2_STEP2.4_FINAL_REPORT.md)

## Diagnostic fields and future telemetry

| Field | Meaning and future use |
|---|---|
| `seq` | Measurement attempt number within a boot. With an explicit boot/session identifier, detect missing or duplicate attempts in an MQTT stream. |
| `uptime_ms` | HAL device uptime in milliseconds. Calculate intervals or detect a restart. Use synchronized device time or explicitly labeled gateway ingestion time for wall-clock timestamps in InfluxDB. |
| `als_valid`, `ps_valid`, `ir_valid` | Channel-specific validity of the raw acquisition. Use these flags to gate numeric storage and Grafana plots. |
| `als_raw`, `ps_raw`, `ir_raw` | Numeric ADC counts when the respective channel is valid. PS counts characterize response to a target. Distance needs separate calibration. |
| `lux` | Provisional Rev 0.86 ambient light estimate, available only with unity calibration and a result below full scale. Store the profile with estimates. |
| `als_full_scale` | The reported ALS ADC reached 65,535. The raw result can be retained with this flag while the lux estimate is unavailable. |
| `object_detected` | Device PS threshold flag with no human-occupancy validation. Unavailable when PS data is invalid. |
| `ir_overflow`, `ps_overflow` | Overflow indications associated with each channel. Retain them as quality diagnostics. |
| `als_status`, `ps_status`, `ir_status` | Per-channel status, including transport errors, invalid configuration/response or overflow. Use for fault counters and alerts in later monitoring. |
| `error` | Aggregate diagnostic result. Preserve the per-channel details when reporting a failure. |

Preserve serial `NA` as unavailable when translating to MQTT. Use null or omit the numeric field and retain its validity and status fields. InfluxDB aggregation and Grafana panels should distinguish valid zeros, missing records and unavailable channels.
