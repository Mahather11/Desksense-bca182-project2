# Step 2.6 integrated firmware foundation

**Status** — Step 2.6D is software-verified. The integrated image creates the I2C2 mutex, three snapshot queues, and one foundation health task. Integrated execution remains unverified.

## Environment

`desksense_step2_integrated` is the ninth PlatformIO environment. It preserves all eight existing environments and uses:

- STM32F407ZGT6 custom board manifest.
- `framework = stm32cube`.
- Cortex-M4F hard-float ABI.
- STM32CubeF4 1.28.3.
- FreeRTOS Kernel 10.3.1.
- TIM6 1 ms HAL timebase.
- SysTick 1 kHz FreeRTOS timebase.
- USART1 115200 baud.

## Heap isolation

`include/FreeRTOSConfig.h` selects:

- 16 KiB for existing environments.
- 32 KiB only when `DESKSENSE_STEP2_INTEGRATED_BUILD=1`.

ELF evidence confirms:

- Existing `desksense_hw11`: `ucHeap` size `0x4000` = 16,384 bytes.
- Integrated environment: `ucHeap` size `0x8000` = 32,768 bytes.

The Step 2.6D build reports 33,424 bytes of PlatformIO SRAM usage. The reserved 32 KiB FreeRTOS heap is included in that figure. Task and queue allocations draw from that reservation at runtime.

## Implemented foundation

The integrated main performs:

1. HAL initialization.
2. Board LED initialization.
3. 168 MHz HSE/PLL system-clock setup.
4. TIM6 HAL timebase initialization.
5. USART1 initialization.
6. Startup identification banner.
7. I2C2 mutex and three snapshot queue allocations.
8. One foundation task creation.
9. Scheduler startup.
10. One-second heap, stack, uptime, and fault health reporting.

The foundation task is not a sensor acquisition task. It demonstrates task creation and reporting infrastructure only.

Task allocation:

- Integrated foundation task: 768 words / 3,072 bytes.
- Priority: `tskIDLE_PRIORITY + 1`.
- Reporting period: 1,000 ms.

## Fault handling

The foundation retains fail-stop fault handling for:

- HAL initialization.
- System-clock initialization.
- HAL timebase initialization.
- UART initialization/transmit.
- Task creation.
- Scheduler return.
- Heap allocation failure.
- Stack overflow.
- Formatting failure.
- Assert failure.

A snapshot allocation error rolls back earlier queues and enters the existing fail-stop path.

## Preserved future constraints

- Environmental acquisition remains on independent PE0/PE1 software I2C.
- AP3216C and ICM20608 remain hardware I2C2 users and require a later shared-bus policy.
- The AHT10/AHT21 model remains unconfirmed.
- AP3216C lux scaling remains provisional.
- Physical I2C2 stuck-bus recovery remains INCONCLUSIVE.
- Production sensor concurrency, deadlines, heap headroom and stack margins remain pending.

## Step 2.6B software verification

- Host regression: 1,913 assertions passed.
- All nine PlatformIO environments built successfully.
- Clean integrated build:
  - RAM: 33,408 / 131,072 bytes.
  - Flash: 13,172 / 1,048,576 bytes.
  - ELF text/data/bss/dec: 13,456 / 124 / 34,828 / 48,408 bytes.
  - ELF: 149,816 bytes; BIN: 13,588 bytes.
- `ucHeap`: 32,768 bytes.
- One `main` symbol.
- SVC, PendSV, SysTick, TIM6_DAC_IRQHandler, `xTaskCreate`, and `vTaskStartScheduler` symbols are present.
- Cortex-M4F hard-float ABI is confirmed.

No hardware execution or UART runtime health record is claimed. Step 2.6C must wait for separate authorization.

## Step 2.6C shared I2C2 mutex

The integrated environment creates one non-recursive priority-inheritance FreeRTOS mutex after UART startup and before the foundation task starts:

```text
I2c2BusMutex_Create()
```

The wrapper records:

- wait time last and maximum
- ownership duration last and maximum
- acquisition/release/timeout counts
- owner-mismatch and recursive-attempt counts

The default acquisition timeout is 50 ms, but callers pass an explicit tick timeout. A 50 ms lock wait does not establish the 100 ms IMU deadline.

The environmental software I2C remains independent. Future AP3216C and ICM20620608 integration must lock complete pair/burst boundaries and release before conversion waits or UART/snapshot work.

The startup I2C2 recovery policy remains startup-only. The mutex prevents concurrent task use but does not prove actual hardware mutual exclusion or priority-inheritance behavior.

## Step 2.6C I2C2 synchronization

The integrated environment adds a non-recursive priority-inheritance FreeRTOS mutex through `i2c2_bus_mutex.h/.c`.

Rules:

- One mutex instance is created after UART startup and before the foundation task starts.
- Startup I2C2 initialization and recovery remain outside concurrent acquisition.
- Each caller acquires for a complete coherent register pair or ICM register burst.
- The mutex is released before conversion delays, retry sleeps, UART transmission, and snapshot publication.
- Recursive acquisition is rejected.
- A caller that does not own the lock cannot release it.
- Mutex allocation failure stops startup through the existing fail-stop policy.

## Step 2.6C final build evidence

- PlatformIO RAM: 33,408 / 131,072 bytes.
- PlatformIO Flash: 13,172 / 1,048,576 bytes.
- ELF text/data/bss/dec: 13,456 / 124 / 34,828 / 48,408 bytes.
- ELF: 149,804 bytes.
- BIN: 13,588 bytes.
- `ucHeap`: 32,768 bytes.
- `I2c2BusMutex_Create` is linked.
- Acquire, release, and stats functions remain in the source and host mocks but are not linked into the foundation ELF because no production caller uses them yet.
- Host tests pass 50 mutex assertions.

Instrumentation records:

- Acquisition count and timeout count.
- Wait time last/maximum.
- Ownership duration last/maximum.
- Release count.
- Owner mismatch count.
- Recursive-attempt count.

The 50 ms acquisition timeout is a bounded lock wait, not a proof of the 100 ms motion deadline. Actual HAL transaction durations and retries remain unmeasured.

The AP3216C register pairs and ICM20608 configuration/burst boundaries require separate task implementation and timing verification. The environmental sensor remains on its independent PE0/PE1 software I2C bus and does not use this mutex.

## Step 2.6D typed snapshots and IPC

The integrated startup allocates one length-one queue per sensor with `SensorSnapshotIpc_Init()` after mutex creation and before the health task or scheduler. Queue handles are private and become immutable after startup. Each future producer owns a zero-initialized working snapshot across attempts. Typed `PublishEnvironmental/Optical/Motion` calls copy values into their respective queues with `xQueueOverwrite()`. Typed `PeekEnvironmental/Optical/Motion` calls copy the latest value out with zero-wait `xQueuePeek()`. Consumers have private copies and one read never removes a snapshot. A queue stays empty until publication. An invalid acquisition can still be a published snapshot. Startup initialization is one-shot and duplicate initialization is rejected. Runtime calls require normal task context and a running scheduler.

All three allocations are checked. On failure, previously created queues are deleted and handles cleared. The integrated malloc hook returns only during this startup queue allocation, so cleanup can finish before the existing fail-stop handler records fault 13. Outside that window, the usual allocation-failure hook still fails immediately. This path performs no UART or tick-dependent wait after pre-scheduler RTOS initialization.

The common metadata holds sequence, planned and completion ticks, last-success state and tick, validity, error counters, I2C2 mutex timeout count, missed deadlines, skipped periods, and release jitter, execution and response ticks. Producer tasks will fill the schedule and counters. Execution means elapsed acquisition start-to-completion time, including bounded waits. Response means planned release-to-completion time. The driver-specific types preserve AHT values and result, AP3216C raw readings, object flag, provisional lux availability and saturation/overflow, and ICM20608 raw/scaled axes, temperature, magnitudes, clipping, and bus and driver result.

`SensorSnapshot_RecordEnvironmental/Optical/Motion` update validity after each attempt. Failed sensing does not advance the last-success tick. For optical data, ALS, proximity and IR retain independent status and last-success timestamps. The optical aggregate is valid when any channel succeeds. A consumer uses the relevant channel's status and availability before displaying lux or the proximity object flag. Conversion stays in the existing drivers.

Consumers call `SensorSnapshot_Status()` with the read-time FreeRTOS tick. At the 1 kHz tick rate the initial environmental, optical and motion freshness limits are 6,000, 3,000 and 500 ms. A sample becomes stale at the exact cutoff. A snapshot with no past success is never successful. A failure with a still-fresh last success is invalid. Staleness takes precedence once the freshness cutoff is reached, and the latest-attempt validity and error remain in the snapshot. Calendar time is outside this model. Unsigned subtraction handles wrap within one tick cycle and cannot distinguish a whole tick cycle of inactivity. These limits are project settings.

The motion helper increments a 32-bit counter when a valid attempt first reports active motion. A held active state creates no further event. A failed attempt clears the displayed active state without changing the historical event counter or latest event timestamp. The latest timestamp and explicit event-presence bit remain available through counter and tick wrap. Each consumer has its own `MotionEventCursor`. `SensorSnapshot_PendingMotion()` computes an unsigned count difference from the cursor. `SensorSnapshot_AcknowledgeMotion()` advances the cursor to the snapshot actually reported only after success. This preserves events across overwrites and failed sends. Acknowledgments must be in order within one boot. A gap of 2^32 or more events is ambiguous. Only the latest event timestamp is retained.

The Cortex-M4F payloads are 76 bytes for environmental, 104 for optical and 120 for motion, or 300 bytes total. The linked `xQueueGenericCreate` adds 72 bytes of control data per queue. The three startup requests total 516 bytes before heap_4 headers/alignment, with an estimated 544-byte debit on the startup heap. This is an allocation estimate. Integrated SRAM is 33,424 bytes and flash is 13,336 bytes. The heap remains 32 KiB and the other eight firmware profiles retain baseline memory sizes. The health task retains its 768-word stack budget. There is no measured runtime heap margin in this step.

The source review of the bundled Cortex-M4F port found that startup mutex and queue creation use zero-wait operations. Pre-scheduler critical nesting leaves BASEPRI masked until the first task starts. Normal startup does not depend on a HAL delay or serial transfer after the allocations. The existing mutex wrapper initializes a kernel mutex and rejects recursion and invalid ownership. In `I2c2BusMutex_Acquire()`, contention against a recorded other owner currently returns `I2C2_MUTEX_OWNER_MISMATCH` before `xSemaphoreTake()`. The earlier 50 mock assertions preserve that behavior. Review and verify the waiting/priority-inheritance policy before enabling concurrent AP3216C and ICM20608 task use.

The latest host run passed 2,126 assertions, including 163 new snapshot and queue assertions. Mock tests cover allocation rollback, overwrite/peek, channel freshness, tick and event rollover, and failed-report acknowledgments. The firmware links queue creation and deletion through startup. Producer and consumer functions remain source-only in the integrated image until called. Real RTOS concurrency, physical bus recovery, integrated hardware execution and IMU deadline compliance remain open. [Step 2.6D build and host evidence](../verification/evidence/phase2-step2.6d-snapshot-ipc-build.txt)
