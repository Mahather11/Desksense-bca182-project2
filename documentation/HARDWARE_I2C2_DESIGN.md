# Hardware I2C2 foundation

## Scope and wiring

`desksense_step2_i2c2_probe` is a separate diagnostic image with one synchronous caller. It enables the STM32Cube I2C HAL only for this profile. The existing PE0/PE1 GPIO software I2C bus serves the verified environmental candidate at 0x38 in its own image. The hardware peripheral generates START, STOP and bus timing on PF1/PF0.

GPIOF and I2C2 clocks are enabled. PF1 is SCL and PF0 is SDA, both AF4 open-drain with low output speed and no internal pull. The board documentation shows external pull-ups. The controller pulls low and releases the lines for high. PG13 and PG12 are left at their reset configuration by this diagnostic.

| Schematic candidate | Onboard seven-bit address | Manufacturer address information | HAL argument |
|---|---:|---|---:|
| AP3216C, INT PG13 | 0x1E | Fixed seven-bit 0x1E | 0x3C |
| ICM20608-G, INT PG12 | 0x68 | 0x68 or 0x69 selected by AD0 | 0xD0 |
| ES8388 codec | 0x10 | 0x10 or 0x11 in two-wire mode, according to the address-select bit | 0x20 |

Board connections and populated devices come from [PIN_MAPPING.md](PIN_MAPPING.md). AF4 is confirmed by ST DS8626 Table 9. See [SOURCES.md](SOURCES.md) for document revisions and sections. Step 2.3C confirmed both lines read high at idle and all three addresses responded. Physical idle voltages, edge timing, actual bus speed and pull-up resistance remain unmeasured. [Physical probe report](../verification/PHASE2_STEP2.3_FINAL_REPORT.md)

## Clock and register checks

I2C2 uses the 42 MHz APB1 peripheral clock. The project clocks remain 168 MHz SYSCLK/HCLK, 42 MHz APB1 and 84 MHz APB2. The HAL sets standard mode at 100 kHz. With a 42 MHz input, the configured `CR2.FREQ` is 42. `CCR = 42,000,000 / (2 × 100,000) = 210` yields nominal 5 µs high and 5 µs low. The standard-mode 1 µs rise-time setting gives `TRISE = 42 + 1 = 43`. Initialization checks the clock and masked register readbacks before allowing operations. TIM6 remains the 1 ms HAL tick and FreeRTOS retains its SysTick configuration.

## API and fault reporting

The project-owned wrapper exposes seven-bit unicast addresses 0x08 through 0x77 and rejects reserved values, null buffers and zero-length data transfers. It shifts each accepted address left once at the HAL boundary. HAL supplies the direction bit. Blocking transmit, receive and 8-bit register read/write wrappers are available for future drivers. These data functions are compiled and tested at the HAL boundary and are unreferenced by the probe. The probe never writes a register or sends data.

Each call checks PF1/PF0 input levels, HAL readiness, the controller BUSY flag and pending START/STOP. One readiness trial uses a 10 ms HAL timeout argument and the data APIs use 20 ms. CubeF4 adds internal BUSY waits using a 25 ms constant and the readiness path has separate START and address phases. The timeout arguments therefore describe HAL wait budgets, and elapsed time can exceed the argument. All waits depend on an advancing TIM6 tick. Use these calls from main or a task with interrupts enabled and keep TIM6 unmasked.

| Output | Interpretation |
|---|---|
| `ACK` | HAL completed an address-only transaction successfully. |
| `NOT_READY_OR_ERROR` | Bare readiness `HAL_ERROR`. CubeF4 1.28.3 clears AF in the readiness helper and can return the same result on exhausted NACK or an address-phase timeout. |
| `NACK` | HAL explicitly reported acknowledgment failure without a competing error. |
| `BUSY` or `LINES_LOW` | Controller/HAL cannot start safely, HAL returned BUSY, or one or both sampled pins are low. Zero attempts means the HAL call was skipped. |
| `TIMEOUT` | HAL timeout, timeout error flag or failed START with the HAL wrong-START marker. |
| `BUS_ERROR` / `ARBITRATION_LOST` | HAL error code or observed peripheral status flag. Per ES0182 §2.10.1, a controller BERR can be spurious, so a lone raw BERR on a successful HAL result is cleared and the successful result retained. |
| `TRANSFER_ERROR` | Other HAL failure. |
| `CLOCK_MISMATCH`, `INIT_FAILED`, `TIMING_MISMATCH` | Initialization rejected the clock, HAL initialization failed, or register readback disagreed. All address operations are disabled. |

The diagnostic allows 150 ms for device power-up and then reports the initial bus state. It tries the three documented addresses only. Each address gets up to two single-trial HAL calls, with a second call only for `NACK` or `NOT_READY_OR_ERROR` and a fresh idle check before it. Each subsequent address has an independent idle check. A fault can prevent further bus transactions, while every candidate still receives its own status line. There is no automatic replay of data writes.

## Ownership and recovery

One owner must serialize I2C2 from its preflight check until the final HAL result is consumed. In a later FreeRTOS application, use one bus-owner task or one mutex shared across the three peripheral drivers. Lock the complete HAL transaction, including repeated START in a register read. Use bounded lock acquisition and release ownership while waiting for device conversions between transactions. ISRs should signal tasks instead of calling the blocking API.

On error, report it and check whether the bus returned to idle before another operation. The probe does not pulse pins, reset targets or attempt automatic bus recovery. Investigate a stuck-low line or persistently asserted BUSY/START with the board procedure. ST ES0182 §2.10.3 documents a misplaced STOP condition that may require an I2C peripheral reset. Any future recovery needs the same exclusive owner and a separate policy for pending writes. An address ACK establishes a responding address with this controller configuration. Part identification, interrupts and sensor/audio acquisition require later verification.

## Step 2.5D startup recovery

An operator reported intermittent `scl_high=1 sda_high=0 busy=1` after MCU RESET. Removing and restoring USB power cleared the condition without reflashing. GPIO input reported a physical low level, so a stale controller BUSY flag alone cannot account for the observation. A reset interrupting a transaction while a shared target remains powered is plausible. The specific target and fault mechanism are unconfirmed. A separate COM5 access-denied incident concerned Windows port ownership, not the board bus.

The existing init checks clocks and timing and the original idle preflight rejects an unavailable bus. The IMU diagnostics now call `HwI2c2_RecoverBus` once at startup if that preflight detects low pins or BUSY. Recovery requires exclusive ownership of the single-controller bus, with no active transfer, interrupt-driven caller, or DMA. The address-probe and AP3216C profiles keep their existing startup policy.

1. Disable I2C2, preload the PF1/PF0 latches to release, and temporarily select GPIO open-drain with the existing external pull-ups. No push-pull drive is used.
2. If SCL stays low after five 1 ms waits, stop without sending clear clocks. When SCL can rise and SDA stays low, clock with SDA released. Verify the observed SCL low and high levels. Stop after SDA reads high or after nine completed clear clocks. The release wait is bounded on every high phase.
3. If SDA releases after clocking, generate a STOP by pulling SDA low with SCL low, releasing SCL and checking it rose, then releasing SDA. The rise used to prepare STOP is separate from the reported clear-clock count. If both pins were already released, skip the clock and STOP sequence.
4. Release both outputs on every path. Following electrical success, reset only the STM32 I2C2 peripheral through RCC, rebuild the HAL handle and restore AF4. Recheck actual SCL/SDA levels, HAL READY, SR2 BUSY, and pending START/STOP after settling. Only a fully idle result proceeds to the address probe. Any failure disables I2C2 and ends IMU startup with the existing fatal indication. There is no automatic target power cycle or repeated recovery loop.

Recovery uses at most 79 calls to `HAL_Delay(1)` with TIM6 running, including the one-time mode and STOP settling delays. This is a bound on software delay calls, with wall time subject to HAL tick rounding and interrupt service. The normal 100 kHz hardware I2C2 timing remains in use after recovery. Recovery is startup-only. In-service acquisition uses the existing transfer timeout, error reporting and invalid-sample handling.

[NXP UM10204 Rev. 7.0 §§3.1.1, 3.1.4 and 3.1.16](https://www.nxp.com/docs/en/user-guide/UM10204.pdf#page=19) describes open-drain signaling, STOP and bus clear. [ST RM0090 Rev. 21 §7.3.8](https://www.st.com/resource/en/reference_manual/dm00031020-stm32f405-415-stm32f407-417-stm32f427-437-and-stm32f429-439-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf#page=239) defines the local I2C2 reset. See [§8.3.10 for GPIO release](https://www.st.com/resource/en/reference_manual/dm00031020-stm32f405-415-stm32f407-417-stm32f427-437-and-stm32f429-439-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf#page=279) and [§27.6.7 for BUSY](https://www.st.com/resource/en/reference_manual/dm00031020-stm32f405-415-stm32f407-417-stm32f427-437-and-stm32f429-439-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf#page=872). [ES0182 Rev. 19 §§2.10.1, 2.10.3–2.10.4](https://www.st.com/resource/en/errata_sheet/es0182-stm32f405407xx-and-stm32f415417xx-device-errata-stmicroelectronics.pdf#page=23) describes spurious BERR, failed START after misplaced STOP, and a conditional repeated-START timing limitation. These do not identify the owner of the observed low SDA. No STM32F1 analog-filter workaround or I2C bitrate change is applied.
