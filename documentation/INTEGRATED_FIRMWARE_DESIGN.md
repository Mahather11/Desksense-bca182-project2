# Step 2.6 integrated firmware foundation

**Status** — Step 2.6E.3A verifies the integrated environmental and optical workload on target over 118 seconds of post-reset observation. The integrated image has a foundation health task, independent environmental and optical tasks, three snapshot queues and one production I2C2 mutex. Contention and priority inheritance remain open. [Hardware report](../verification/PHASE2_STEP2.6E3A_HARDWARE_REPORT.md)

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

The Step 2.6E.3 build reports 33,532 bytes of PlatformIO SRAM usage. The reserved 32 KiB FreeRTOS heap is included in that figure. Task and queue allocations draw from that reservation at runtime.

## Implemented foundation

The integrated main performs:

1. HAL initialization.
2. Board LED initialization.
3. 168 MHz HSE/PLL system-clock setup.
4. TIM6 HAL timebase initialization.
5. USART1 initialization.
6. Startup identification banner.
7. Shared I2C2 initialization, idle check and recovery if needed.
8. I2C2 mutex and three snapshot queue allocations.
9. Foundation health, environmental and optical task creation.
10. Scheduler startup.
11. One-second heap, stack, uptime, fault and sensor reporting.

The foundation task owns runtime USART1 reporting. It peeks the environmental and optical snapshots once per report cycle.

Task allocation:

- Integrated foundation task: 768 words / 3,072 bytes.
- Priority: `tskIDLE_PRIORITY + 1`.
- Reporting period: 1,000 ms.

## Fault handling

The foundation retains fail-stop fault handling for:

- HAL initialization.
- System-clock initialization.
- HAL timebase initialization.
- UART initialization and startup transmission, and non-timeout runtime transmission failure.
- Task creation.
- Scheduler return.
- Heap allocation failure.
- Stack overflow.
- Formatting failure.
- Assert failure.

A snapshot allocation error rolls back earlier queues and enters the existing fail-stop path.

## Preserved future constraints

- Environmental acquisition remains on independent PE0/PE1 software I2C.
- AP3216C is the sole integrated runtime hardware I2C2 user. Concurrent use by ICM20608 requires target contention and timing verification.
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

The source review of the bundled Cortex-M4F port found that startup mutex and queue creation use zero-wait operations. Pre-scheduler critical nesting leaves BASEPRI masked until the first task starts. Normal startup does not depend on a HAL delay or serial transfer after the allocations. The existing mutex wrapper initializes a kernel mutex and rejects recursion and invalid ownership. The Step 2.6D review found an early owner-mismatch return before `xSemaphoreTake()` under contention. Step 2.6E.1 corrected this path. Verify contention on target before enabling concurrent AP3216C and ICM20608 task use.

The latest host run passed 2,126 assertions, including 163 new snapshot and queue assertions. Mock tests cover allocation rollback, overwrite/peek, channel freshness, tick and event rollover, and failed-report acknowledgments. The firmware links queue creation and deletion through startup. Producer and consumer functions remain source-only in the integrated image until called. Real RTOS concurrency, physical bus recovery, integrated hardware execution and IMU deadline compliance remain open. [Step 2.6D build and host evidence](../verification/evidence/phase2-step2.6d-snapshot-ipc-build.txt)

## Step 2.6E.1 bounded mutex contention

The defect was in `I2c2BusMutex_Acquire()`. When `acquired` was true, the current owner correctly received `I2C2_MUTEX_ALREADY_OWNED`, but every other requester immediately received `I2C2_MUTEX_OWNER_MISMATCH`. That branch prevented the actual FreeRTOS mutex from blocking the requester or applying priority inheritance. The new host regression reproduced this failure on the Step 2.6D source.

The wrapper now rejects only recursion in this acquire check. A different task calls `xSemaphoreTake()` with its requested wait of 0–50 ticks. The wrapper leaves its critical section before the kernel call. A failed take records an explicit timeout and elapsed wait, leaving ownership to the current holder. Only a successful take publishes a new owner and acquisition tick. Owner mismatches are counted for invalid releases. Release still checks ownership, clears wrapper metadata before `xSemaphoreGive()` can wake a waiter, and restores the previous owner and tick on a failed give. Stats remain protected and duration uses unsigned subtraction across tick wrap.

ISR context is rejected before entering a task critical section. Before scheduler start, creation is permitted and take/release operations are rejected. With the scheduler suspended, a positive wait is rejected. The installed FreeRTOS 10.3.1 `xQueueSemaphoreTake()` explicitly asserts against a nonzero wait in this state. A zero-wait take and other nonblocking task operations remain available. Creation uses `xSemaphoreCreateMutex()` and the bundled `prvInitialiseMutex()` seeds it with a zero-wait send. The Cortex-M4F port resets its startup critical nesting when the scheduler starts and clears BASEPRI on first task entry. Startup has no tick-dependent wait after mutex creation.

The host mocks maintain separate kernel and wrapper owners. One test advances ticks and releases from Task A inside Task B's simulated wait. A separate test lets Task B acquire inside A's mock give, before A returns, and verifies B's metadata survives. Further checks cover busy timeouts and zero-wait failure, recursion, unauthorized and failed releases, tick wrap, and ISR and scheduler guards. The mutex suite has 333 assertions and the full regression has 2,409. All nine builds passed, including a clean integrated build. Integrated memory remains 33,424 B SRAM, 13,336 B flash and a 32 KiB FreeRTOS heap. The Step 2.6E.1 ELF linked mutex initialization. Step 2.6E.3 links take and release for the optical task. [Step 2.6E.1 evidence](../verification/evidence/phase2-step2.6e1-mutex-contention.txt)

### Later runtime contention verification

Run these checks only in a separately authorized runtime test. Use the same mutex with synthetic work and a guarded RAM counter so no sensor or electrical fault is required. Record tick-stamped task, result, owner, and protected counter transitions in bounded RAM, and inspect or emit the trace after the lock is released.

1. Use a low-priority owner A and higher-priority requester B. Synchronize their start so A acquires first and B calls acquire with a positive timeout while A holds the mutex. Have A release before the bound. Verify the trace shows B blocked, A released, then B acquired and released, with no overlapping protected work or owner-mismatch result. Check owner IDs and acquisition, release and timeout counts against the trace.
2. Keep A's synthetic ownership past B's requested wait in a separate trial. Capture B's timeout, unchanged A ownership, and a later successful acquisition. Repeat with zero wait and with the maximum 50-tick request. Check the kernel wait budget using RTOS ticks and record any scheduler dispatch delay separately from the wait result.
3. For priority inheritance, include a ready medium-priority witness during the bounded handoff scenario or capture effective priority with kernel tracing. Observe that A runs with inherited priority while B is blocked, then returns to its base priority after release with no other locks held. A successful handoff alone does not establish priority inheritance.
4. Repeat the handoff and timeout scenarios, requiring progress, matching ownership metadata and no deadlock. Compare time and memory margins with those needed for future real I2C2 transactions. The independent environmental sensor can be integrated separately.

[FreeRTOS mutex API](https://github.com/FreeRTOS/FreeRTOS-Website-Content/blob/main/content/en-us/Documentation/02-Kernel/04-API-references/10-Semaphore-and-Mutexes/06-xSemaphoreCreateMutex.md) · [FreeRTOS semaphore take API](https://alpha.freertos.org/Documentation/02-Kernel/04-API-references/10-Semaphore-and-Mutexes/12-xSemaphoreTake)

## Step 2.6E.2 environmental acquisition

`EnvironmentalTask_Run` is created once at priority 2 with a 384-word stack. It is the sole integrated owner of the documented PE0/PE1 software I2C bus and reuses `SoftI2cStm32_Init`, the existing AHT adapter, the candidate AHT driver and the `0x38` calibrated-ready gate. It publishes environmental snapshots only. The foundation health task remains at its previous priority, stack and one-second period and is the only USART1 writer. The fitted AHT10/AHT21 model remains unconfirmed. [Environmental protocol and pin facts](ENVIRONMENTAL_SENSOR_DESIGN.md)

Microsecond edge timing, open-drain signaling and cycle-based timeouts stay in the existing DWT adapter. The environmental task's millisecond callback blocks with `vTaskDelay(pdMS_TO_TICKS(ms) + 1)` for positive waits. At 1 kHz the extra tick preserves the driver's minimum wait across fractional tick phase. The driver uses that callback for power-up, measurement settle, conversion and bounded busy polls with the bus inactive. The isolated diagnostic still supplies its own HAL delay callback. HAL TIM6 is untouched. [FreeRTOS tick resolution](https://www.freertos.org/tick-resolution.html)

The bit-banged transaction leaves interrupts enabled. Preemption can lengthen bus phases and consume time in the existing 1 ms stretch and 5 ms transaction checks. Those cycle limits are checked when execution resumes and do not promise a maximum wall-clock hold under preemption. Failure uses the existing byte-error/STOP cleanup. A stuck line, lost readiness or setup failure becomes an invalid snapshot. No new electrical recovery, reset, calibration write or indefinite retry is introduced. The task tries adapter setup only when unbound, checks readiness once per eligible release when uninitialized, and performs at most one driver read per release. A read may use the driver's five bounded polls. Transport failure forces a readiness recheck on the next release. Invalid data leaves the last-success tick intact. Task allocation failure uses the integrated fail-stop policy.

The first attempt starts when the task is scheduled. Following attempts use the original 2,000 ms grid and `vTaskDelayUntil()`. The shared `periodic_acquisition.h` helpers record planned and actual start ticks, completion, release jitter, execution and response. A deadline miss means response exceeds the 2,000 tick period. At exact deadline the completed attempt meets its deadline. Releases at or before the scheduling decision are counted and skipped, including a release equal to completion. The task then waits on the next grid slot instead of draining missed releases. Delays after publication are accounted for before the next wait and carried into the next snapshot. Unsigned tick differences handle wrap within one tick cycle. Sequence advances once per attempt. The communication counter counts bus setup and transport failures. The acquisition-failure counter also includes readiness, busy and invalid-data failures. Environmental acquisition does not use hardware I2C2. [FreeRTOS absolute period API](https://freertos.org/Documentation/02-Kernel/04-API-references/02-Task-control/02-vTaskDelayUntil)

The task publishes every completed attempt with the existing environmental latest-value queue, including never-successful and invalid snapshots. The health task peeks, samples the current tick after copying the snapshot, and applies the 6,000 ms freshness cutoff. It keeps the existing heap and health line and adds a bounded environmental line. Measurements appear only in `CURRENT` state. Failed, stale and empty readings show `NA` for values, with age also `NA` until the first success. The stack field is the environmental task's high-water reading in bytes.

Illustrative environmental line from the existing health task:

```text
env seq=2 state=CURRENT valid=1 age_ms=720 temp_c=24.31 rh_pct=46.75 error=NONE comm=0 failures=0 misses=0 skipped=0 envStack=960B
```

The new `start_tick` expands the three typed queue payloads to 80, 108 and 124 bytes. The same startup queues are retained. The Cortex-M4F build requests a 1,536-byte environmental stack and an 84-byte TCB. With heap_4 headers and alignment, the environmental task is estimated to debit 1,640 B and the enlarged queue payloads add 16 B, for about 1,656 B more reserved-heap use than Step 2.6E.1. These are allocation estimates. No actual heap or stack headroom has been measured on the board.

The host test runs the task loop and real AHT driver with mocked software-I2C transactions, ticks and snapshot publication. It covers successful reads, bounded readiness retries, bad frames, transport failures, stale and never-successful states, sequenced publication, wraparound, and skipped periods after acquisition and publication delays. Integrated SPI/network, AP3216C and ICM20608 production acquisition remain outside this step. Target verification still needs PE0/PE1 waveform and timing under preemption, measured task cadence and deadline margins, UART output, heap/stack headroom, and continued health reporting through sensor failures. [Step 2.6E.2 verification evidence](../verification/evidence/phase2-step2.6e2-environmental-task-build.txt)

The clean integrated build reports 33,428 B SRAM and 18,040 B flash. The integrated heap remains 32 KiB. All eight isolated images retain their baseline sizes. The complete host suite passed 2,444 assertions.

## Step 2.6E.3 optical acquisition

`OpticalTask_Run` polls the AP3216C at seven-bit address `0x1E` on hardware I2C2, PF1 SCL and PF0 SDA, using the existing 100 kHz HAL configuration. It runs at priority 3 with a 512-word stack and a 1,000 ms absolute release grid. The environmental task keeps independent ownership of PE0/PE1. The health task remains the sole runtime USART1 owner. [AP3216C protocol and mappings](AP3216C_DESIGN.md)

Integrated main owns hardware I2C2 startup. Before creating RTOS objects it initializes the controller, waits 20 ms for AP3216C power settling with TIM6 active, and checks actual bus idle. If lines are low or the controller is busy, it calls the existing bounded startup recovery once. That helper may reinitialize the controller after a local I2C2 reset and verifies idle before reporting success. The result is passed to the task in an immutable startup configuration. A failed bus startup yields periodic optical unavailable snapshots with the startup error. Environmental acquisition and health reporting still start. Allocation or synchronization invariant failure retains fail-stop behavior. Runtime optical retries never reinitialize or recover hardware I2C2. Physical bus clear remains INCONCLUSIVE. [Existing startup recovery policy](HARDWARE_I2C2_DESIGN.md#step-25d-startup-recovery)

The integrated AP3216C port takes the existing priority-inheriting mutex for one register operation, each mode write/readback group, or each low-then-high channel pair. Each runtime transaction verifies ownership before using the bus. Read-pair attempts latch the low register again after a retry. Each group has a wait request of at most 50 ticks. Lock timeouts count separately and terminate that group without a HAL transfer or HAL retry. The driver can still read other channels after a pair timeout. The 1 ms STOP guard before the group runs outside the mutex. When a group has a second transaction, the 1 ms STOP guard between its two operations remains under the lock so another caller cannot split the group. The existing 200 ms first conversion and 5 ms transient-error retry waits run outside the mutex, with FreeRTOS blocking and one extra tick to preserve the requested minimum. Ownership ends before publication or USART1 output. The isolated diagnostic keeps its adapter and timing.

The driver reads six configuration registers on initialization. Up to two mode writes with readback add four operations, for a maximum of ten. The first configuration read provides address response evidence for the integrated path. The isolated address-only probe is still available. Normal polling makes one mode read plus six register reads. Each channel pair retries at most once on BUSY, TIMEOUT or NACK, which raises the acquisition ceiling to 13 calls and the first initialization-plus-acquisition ceiling to 23. Failed sensor initialization is retried at the next eligible one-second release. The existing driver validates continuous ALS, proximity and IR mode and the supported PS timing. Clock configuration, HAL timebase and register decoding are unchanged.

The hardware wrapper prechecks the line states, HAL READY, BUSY and pending START/STOP. Each blocking register call supplies a 20 ms data timeout. CubeF4 also has a 25 ms internal BUSY wait and uses one start tick for the relevant HAL memory-operation waits. Using about 26 ms per transfer for timeout and tick granularity and up to 2 ms of in-group STOP guard gives analytical intervals of about 26 ms for one transaction and 54 ms for a two-transaction group. To that estimate add software overhead, preemption and dispatch delays. It excludes the separate lock wait and retries, which each take a fresh lock. Hardware timing and deadline guarantees require target measurements. [STM32F4 HAL I2C implementation](https://github.com/STMicroelectronics/stm32f4xx-hal-driver/blob/master/Src/stm32f4xx_hal_i2c.c)

The task records actual start, completion, release jitter, execution and response. Response over 1,000 ticks increments the deadline count. Expired releases are skipped on the absolute grid. Instrumentation records per-attempt elapsed tick totals for lock waits, lock ownership and hardware wrapper calls, plus the longest single lock hold in that attempt. Wrapper duration includes idle prechecks, HAL execution when reached and scheduler delays, and is distinct from wire time. Communication errors count failed hardware calls, even if a retry succeeds. Acquisition failures count non-OK aggregate driver results. Tick subtraction handles wrap within one tick cycle. [FreeRTOS absolute period API](https://freertos.org/Documentation/02-Kernel/04-API-references/02-Task-control/02-vTaskDelayUntil)

Every attempt publishes to the existing length-one optical queue, including startup failures and partially valid samples. ALS, PS and IR keep separate validity, flags and last-success ticks. The health task peeks and applies the 3,000 ms freshness limit to each channel. A successful ALS raw reading can still be saturated, in which case the provisional lux estimate is unavailable. PS and IR overflow invalidate only the affected channel. Object detection is the AP3216C threshold flag and provides no evidence of human occupancy.

The one-second health cycle writes separate health, environmental, optical, optical diagnostics and optical timing records. A temporary host harness formatted wide values into 199, 215, 120, 194 and 84 bytes respectively, each within its 256-byte formatting buffer and the UART's 384-byte per-call cap. There is no combined record buffer. Each transmit uses the existing 50 ms timeout. If a higher-priority transfer stretches runtime reporting enough for HAL to time out, the health task drops the remaining records for that cycle and emits a line boundary before resuming on the next one. The HAL restores UART readiness on timeout. Startup UART errors and non-timeout runtime failures retain the previous fault policy.

The 61 new host assertions and the 2,444-assertion baseline passed. All nine profiles and a clean integrated rebuild passed. The integrated image uses 33,532 B SRAM and 26,004 B flash, with the existing 32 KiB heap and Cortex-M4F hard-float ABI. The optical stack is 2,048 B and the TCB request is 84 B. The task uses an estimated 2,152 B of heap including allocator overhead, with 16 B additional startup heap for the enlarged optical queue. The AP3216C state, port, adapter and snapshots are stack-local and are included in the stack budget. [Build and test evidence](../verification/evidence/phase2-step2.6e3-optical-task-build.txt)

### Target checks before concurrent I2C2 acquisition

1. Step 2.6E.3A captured startup following the observed reset, the idle I2C2 status, independent channel response, environmental continuity, and heap and stack margins for the measured workload. Dedicated integrated cold-cycle and long-duration reliability evidence remain outside that checkpoint. [Hardware report](../verification/PHASE2_STEP2.6E3A_HARDWARE_REPORT.md)
2. Run Step 2.6E.3B in a separately authorized diagnostic image, following the [target contention procedure](#step-26e3b-target-contention-diagnostic-plan).
3. Measure register-group ownership and wait times with a tick trace and wire timing if available. Compare these data with the future IMU budget for release jitter, bus wait, transfer and response. Gate concurrent optical and IMU execution on those results and separate approval. A 50-tick wait request alone provides no 100 ms deadline assurance.

## Step 2.6E.3B target contention diagnostic plan

Planning only. Use a separate diagnostic build profile based on `desksense_step2_integrated`. Keep the environmental, optical and health tasks and their normal production mutex, priorities, periods, and bus transactions. Add one dedicated test instance of `I2c2BusMutex` protecting a synthetic RAM counter. The test tasks perform no HAL I2C calls and control no physical pins. Enable `INCLUDE_uxTaskPriorityGet` only for the diagnostic profile so the target can record effective priorities. [FreeRTOS priority API](https://www.freertos.org/Documentation/02-Kernel/04-API-references/02-Task-control/05-uxTaskPriorityGet) · [FreeRTOS mutex semantics](https://freertos.org/Real-time-embedded-RTOS-mutexes.html)

Use low owner A at priority 1, medium witness M at priority 3, and high requester B at priority 4. Use direct task notifications for deterministic ordering, bounded RAM slots for tick-stamped events and an event sequence for same-tick ordering. Use bounded waits with an explicit failure result if synchronization or an entire trial exceeds a proposed 250-tick budget. The existing health task remains the UART owner and emits the synthetic trace after the trial releases the test mutex. Avoid per-iteration allocation and report trace overflow explicitly.

| Trial | Proposed target acceptance |
|---|---|
| Handoff and priority inheritance | A acquires before waking B. B makes M ready and requests the mutex with a 50-tick budget. A runs while B is waiting and M is ready, and logs effective priority 4 while owning the mutex. A exits the protected region before B enters it and returns to priority 1 after giving it. B succeeds within its wait budget and releases. Use trace event ordering for protected-region boundaries because B can preempt A inside give. |
| Zero wait and bounded timeout | B first makes a zero-wait request while A owns the mutex and receives `TIMEOUT` without blocking. In the same trial or an explicitly separate run, B requests 50 ticks while A retains synthetic ownership for a controlled interval past the expiry. B returns `TIMEOUT` without entering the protected region. The kernel tick budget is 50 ticks. Record elapsed wall ticks separately and explain any excess with dispatch or interrupt latency before accepting. A remains owner until release. A later B take and release succeeds. |
| Exclusivity and progress | At least ten complete repetitions of each trial, with no overlapping guarded activity, unauthorized ownership, unexpected errors, trace drops, deadlocks or incomplete trials. Successful acquisitions and releases balance at each trial boundary, and timeout totals match deliberately expired requests. |
| Acquisition regression | Capture consecutive one-second health records across the trials and at least ten before and ten after. Confirm continuing environmental two-second and optical one-second snapshots, with no new communication errors, missed deadlines, skipped releases, faults or production mutex timeouts. Record stack and heap minima for the diagnostic load. |

Illustrative records for the future diagnostic:

```text
mutex_diag trial=handoff event=A_ENTER effective=1 owner=A
mutex_diag trial=handoff event=B_WAIT requested=50 witness=READY
mutex_diag trial=handoff event=A_INHERITED effective=4 owner=A
mutex_diag trial=handoff event=A_LEAVE_REGION
mutex_diag trial=handoff event=B_ENTER result=OK owner=B
mutex_diag trial=handoff event=A_RESTORED effective=1
mutex_diag trial=timeout event=B_RESULT result=TIMEOUT requested=50 elapsed=50
mutex_diag trial=timeout event=B_RETRY result=OK
mutex_diag result=PASS overlap=0 trace_dropped=0 timeouts_expected=1
```

A successful diagnostic would demonstrate kernel contention and priority inheritance on this board. Compare separate target measurements of real register ownership and wait against the future IMU's 100 ms response budget before enabling simultaneous hardware I2C2 acquisition.
