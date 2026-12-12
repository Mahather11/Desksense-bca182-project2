# Step 2.6 integrated firmware foundation

**Status** — Step 2.6E.4 is software-verified. Production contains independent environmental acquisition and shared-I2C2 optical and motion acquisition. Step 2.6E.3B established contention on a separate mutex. Its capture reached 63 seconds of the original 65-second criterion. The project owner proceeded with software integration. Concurrent physical timing remains open. [Contention hardware report](../verification/PHASE2_STEP2.6E3B_HARDWARE_REPORT.md)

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

The Step 2.6E.4 production build reports 33,552 bytes of PlatformIO SRAM usage. The reserved 32 KiB FreeRTOS heap is included in that figure. Task and queue allocations draw from that reservation at runtime.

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
9. Foundation health and sensor task creation. Production includes motion and the separate diagnostic profile includes the synthetic contention tasks.
10. Scheduler startup.
11. One-second heap, stack, uptime, fault and sensor reporting.

The foundation task owns runtime USART1 reporting. It peeks each active sensor queue once per report cycle.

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
- AP3216C and ICM20608 share the production hardware I2C2 mutex. Concurrent timing remains pending on target.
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
2. The Step 2.6E.3B target trace establishes contention, handoff, timeout and priority inheritance for the separate test mutex. The recorded observation-duration deviation awaits owner disposition. [Hardware report](../verification/PHASE2_STEP2.6E3B_HARDWARE_REPORT.md)
3. Measure register-group ownership and wait times with a tick trace and wire timing if available. Compare these data with the future IMU budget for release jitter, bus wait, transfer and response. Gate concurrent optical and IMU execution on those results and separate approval. A 50-tick wait request alone provides no 100 ms deadline assurance.

## Step 2.6E.3B target contention diagnostic plan

The implemented `desksense_step2_mutex_contention` profile extends the integrated image. It enables task-state and effective-priority queries and terminal task suspension only in the diagnostic build. All nine original firmware binaries match the preceding baseline. The diagnostic keeps the production mutex, sensor acquisition and snapshot IPC, plus the same health task and 32 KiB heap. [Manual test and acceptance](../verification/PHASE2_STEP2.6E3B_HARDWARE_TEST.md)

The diagnostic uses one separate instance of the existing `I2c2BusMutex` and a RAM counter. Owner A runs at priority 1, witness M at 3, and contender B at 4, each with 256 words of stack. The stack allowance covers the mutex, queue/notification and trace call chains. The workers perform no formatting or wire I/O. The priority-3 optical task can share M's scheduler level. A boosted to priority 4 outranks M and optical while B is blocked, which is checked with kernel task-state and effective-priority APIs. [FreeRTOS effective priority API](https://www.freertos.org/Documentation/02-Kernel/04-API-references/02-Task-control/05-uxTaskPriorityGet) · [FreeRTOS mutexes](https://freertos.org/Real-time-embedded-RTOS-mutexes.html)

Ten repetitions begin on a one-second grid after a 12-second warm-up. Direct notifications carry repetition and phase tokens. A pending token cannot be overwritten and every receive checks the expected token. Live waits are bounded. A failing step halts subsequent rounds and attempts to release any owned test mutex. Workers enter a terminal suspended state after completion or cleanup, retaining their fixed allocations.

- A takes the mutex, checks recursive-take rejection and wakes B. B checks non-owner-release rejection, makes M ready and enters the real semaphore wait. A observes B blocked, M ready and its own priority at 4 while it owns the mutex. M executes a fixed 128-iteration workload. B acquires after A leaves the guarded region. B keeps its ownership until A confirms priority restoration after giving the mutex. B then checks its ownership again before giving it.
- A takes the mutex again. B receives the zero-wait timeout, then blocks with a 50-tick budget. A remains owner until B reports timeout, then verifies ownership and effective priority 1 before releasing. B retries after that release and succeeds. The diagnostic accepts an elapsed 0–1 tick for zero wait and 50–52 caller ticks for timed wait. The tolerance includes tick sampling and short dispatch/interrupt latency. Each accepted repetition also checks four acquisitions and releases, two timeouts, one rejected recursive acquisition and one rejected non-owner release against cumulative wrapper statistics.
- A protected region marker spans the work and selected handoff waits. Actual mutex ownership is checked before an increment, and overlap or an out-of-order value is a failure. Each repetition checks the event order and the four expected increments under the existing wrapper. The terminal counter is 40. A successful handoff can report zero elapsed ticks when the block and wake fall within the same 1 ms tick. The recorded blocked state and actual priority rise are the wait evidence.

The 200-event synchronized trace is stored in 3,208 B of BSS, including bookkeeping. UART output starts after the repetitions end and the test mutex is clear. The health task emits at most eight trace records per cycle, always after its usual sensor and health records. A timed-out send leaves the trace cursor unchanged and uses the existing next-cycle UART resync before retrying. A trace overflow is a failed test, and a failed cleanup with unresolved ownership suppresses the trace and emits an explicit failed verdict. The host format and UART harness acknowledged 200 records in order across two injected timeouts, with a maximum tested line of 162 B inside the 256 B formatter and 384 B UART cap.

All 2,560 host assertions and all ten PlatformIO builds passed, including clean builds of both integrated profiles. The diagnostic image uses 36,916 B SRAM and 31,468 B flash. The normal integrated image remains at 33,532 B SRAM and 26,004 B flash. The diagnostic adds an estimated 3,464 B of runtime allocation from the existing heap, including three 1,024 B stacks, three 84 B TCB requests, one mutex and heap_4 overhead. The measured Step 2.6E.3A resource margins describe the earlier workload. The target measurements for this diagnostic workload are recorded below. [Build and ELF evidence](../verification/evidence/phase2-step2.6e3b-contention-build.txt)

A hardware pass for the synthetic mutex is a prerequisite for assessing production optical/IMU contention. The real register-ownership intervals, scheduling delays and motion response under concurrent I2C2 use still need their own measurements.

### Step 2.6E.3B target result

The 200-event trace verifies ten handoffs, ten inherited priorities of 4, twenty restorations to priority 1 and ten 50-tick timeouts, plus a successful retry in each repetition. The production sensors continued through all 63 consecutive health records. The verdict was sent with the 47,000-tick health cycle, and 16 health records followed it. Current and minimum-ever free heap were 21,048 B. Environmental, optical and health stack headroom reached 1,020 B, 1,464 B and 1,552 B respectively. Diagnostic-worker stack minima were not reported. The capture reached 63 seconds of uptime, two seconds short of the planned 65, and awaits owner disposition. [Hardware report](../verification/PHASE2_STEP2.6E3B_HARDWARE_REPORT.md)

## Step 2.6E.4 motion acquisition plan

**Software implementation complete. Target verification pending.** The project owner authorized Step 2.6E.4 after the functional Step 2.6E.3B mutex PASS. The historical observation remains 63 seconds against the original 65-second criterion. The previous hardware report and acceptance procedure are preserved. [Step 2.6E.3B hardware report](../verification/PHASE2_STEP2.6E3B_HARDWARE_REPORT.md)

The ICM20608 task uses seven-bit address `0x68` on PF1/PF0 hardware I2C2 at 100 kHz. It runs at FreeRTOS priority 4, uses a 768-word stack, and publishes to the pre-existing length-one motion queue on a 100 ms release grid. A consumer uses a 500 ms freshness threshold. The normal integrated profile enables the motion task. The contention profile uses the common integrated flags and source filters with optical and environmental acquisition and the synthetic mutex tasks. The motion-specific driver hooks, IPC fields, producer, and reporter are absent from that profile. There are still ten PlatformIO environments.

### Initialization and shared-bus transactions

Integrated startup remains the sole I2C2 initializer and retains its existing bounded startup recovery. The motion task uses the shared startup result and waits at least 110 ms before IMU access. The driver's `WHO_AM_I` read gates all configuration writes at value `0xAF`. This address read also tests whether the device responds. The standalone diagnostic retains its address-only probe. The motion task preserves the 6 ms wake and 100 ms settling delays, ±2 g and ±250 degrees/s ranges, 100 Hz internal rate, existing DLPF and register readback, signed-axis and temperature conversion, and clipping rules. The ID supports compatibility with the expected register map. It does not uniquely identify the fitted part. [Validated IMU configuration](ICM20608_DESIGN.md)

| Group | Production ownership boundary |
|---|---|
| Identity, configuration checks, and readiness clear | Each complete HAL register transaction is guarded. The five-byte profile check remains one transaction. |
| Initialization configuration | Each write/readback pair stays under one lock. The wake write and later readback are separate because of wake settling. |
| Ready polling and frame | The mutex is dropped after every not-ready poll and stays released during each readiness or retry wait. When ready is observed, the status read, 14-byte burst from `0x3B`, and status post-check stay in one coherent group. A new update at the post-check causes frame rejection. |
| End of group | Every successful take releases on the success or error path. Runtime hardware access checks current ownership before issuing the call. The only bus wait under ownership is the existing STOP allowance when the precheck is non-idle. There is no controller or sensor reset from either task. |

Hardware-wrapper access timing is summed separately from mutex wait and lock hold. Snapshot publication, hysteresis/decoding, and serial reporting run outside the shared mutex. Optical latch pairs, scheduling and sensor configuration follow the existing code. A mutex release failure remains an ownership invariant violation and uses the existing fail-stop assertion. [ICM20608-G register map](https://invensense.tdk.com/wp-content/uploads/2015/03/RM-000030-v1.0.pdf#page=15)

An unsuccessful initialization publishes an invalid initializing snapshot with the driver and bus results. Failed initialization is retried at a bounded one-second interval. An unavailable startup bus remains an unavailable motion source and the task issues no transfers. Successful initialization starts a fresh release grid. Configuration drift invalidates the current attempt and reinvokes the guarded initialization path. Initialization timing has its own count and is excluded from periodic miss accounting.

### Timing and retry budget

The steady-state budget is measured from the planned release. Wrap-safe tick subtraction tracks release jitter, acquisition execution and response, wait, hold and wrapper time, and deadline misses and skips. The wrapper uses the existing 20 ms argument for HAL memory reads and writes. In the installed CubeF4 source, the 25 ms BUSY poll, START and master address handling, subaddress/TXE/repeated START, and receive RXNE/BTF paths use the original HAL call tick. The BUSY and transfer limits are therefore not additive for these blocking paths. Timeout checks run when the code executes and some check elapsed strictly greater than the allowance. [STM32 HAL I2C memory register implementation](https://raw.githubusercontent.com/STMicroelectronics/stm32f4xx-hal-driver/v1.8.5/Src/stm32f4xx_hal_i2c.c)

Software reserves 26 ticks for the HAL call and two ticks for the conditional 1 ms STOP margin. Before acquiring, the allowed wait is the smaller of 50 ticks and the time left after one 28-tick reservation. After acquiring, budget and ownership are checked before the hardware call. The burst is admitted only if 56 ticks remain for the burst and post-check. A readiness or retry sleep only starts when the sleep and the next transaction fit. Driver frame retries remain limited to the existing two attempts on overrun or specified transient errors. At the upper path the legacy driver can reach 23 operations and 34 ms of requested waits. The integrated task can finish sooner with `BUDGET_EXHAUSTED`. It preserves HAL completion for transfers already underway, rejects a decoded frame completed after the deadline, and skips expired releases instead of executing catch-up transfers. Completion at exactly 100 ticks meets the deadline. The next coincident release is skipped under the existing scheduling policy.

The reserve is analytical. It is not a deadline guarantee. Scheduler delay, interrupt latency, HAL polling and timeout dispatch, and actual co-owner holds can consume the remaining time. A 50-tick mutex limit alone cannot guarantee a 100 ms response. Budget denials, mutex timeouts, hardware-wrapper communication errors, and late completion are reported separately. [FreeRTOS absolute scheduling](https://en.freertos.org/Documentation/02-Kernel/04-API-references/02-Task-control/03-xTaskDelayUntil)

### Snapshots and reporting

The task publishes signed raw and converted accelerometer and gyro axes, magnitudes, absolute acceleration deviation, die temperature, clipping, timing and errors. Invalid or late samples do not replace the last-success tick. The status reporter evaluates age when it peeks the queue and distinguishes EMPTY, NEVER_VALID, INVALID, STALE, and CURRENT. Non-current records leave measurement values unavailable.

The producer uses the existing motion hysteresis. Two valid qualifying samples assert motion at absolute acceleration deviation ≥0.15 g or gyro magnitude ≥15 °/s. Three valid qualifying samples clear when deviation ≤0.08 g and gyro magnitude ≤8 °/s. An invalid, clipped, or late attempt resets the detector's active and consecutive state, as in the isolated acquisition path. It preserves the cumulative event count and timestamp. A later two-sample assertion can start another event. The event counter increments only on an inactive-to-active transition. Modulo unsigned arithmetic preserves pending counts across wrap and snapshot overwrites. The latest timestamp retains only the latest event.

The one-second health task owns USART1 and emits the additional motion, motion diagnostics, timing and event records after the existing reports. It advances its event cursor after all motion records for one snapshot are transmitted. The existing UART timeout path resynchronizes at the next cycle. Transmit success records local completion, leaving host receipt unknown. Wide-value host tests produced a maximum line of 218 B within the 256 B formatting buffer and 384 B UART cap.

The final normal integrated build uses **33,552 B SRAM** and **33,064 B flash** and retains the 32 KiB FreeRTOS heap. The motion stack request is 3,072 B, with a compiled 84 B TCB. The heap estimate is **3,208 B** of incremental allocation including the larger motion queue. The estimate draws from the reserved heap already counted in static SRAM. The physical stack and heap minima remain to be measured. The nine other firmware binaries match the prior evidence. [Build and regression evidence](../verification/evidence/phase2-step2.6e4-motion-task-build.txt)

## Step 2.6E.5 concurrent acquisition verification plan

1. After separate authorization, capture startup on the candidate integrated firmware, including the shared I2C2 result, successful IMU readiness, and first current environmental, optical and motion values. Keep the preserved single-optical and synthetic-contention evidence as comparison baselines. Use ordinary physical operation and leave wiring and recovery triggers untouched.
2. Capture at least two minutes of steady acquisition through quiet and controlled motion periods. Retain per-attempt timing data or use a separately authorized bounded trace or histograms for full-rate metrics. The one-second reporter is a latest-value view and cannot establish a distribution over every 100 ms release. Track the expected ten motion releases per second, one optical release per second and one environmental release per two seconds after their respective startup epochs. Account for reported skips, invalid attempts, and any new initialization epoch explicitly.
3. Compute sample counts and minimum, median, 95th percentile, 99th percentile and maximum for motion response, release jitter, mutex wait and ownership duration. Keep optical and motion lock measurements separate. Compare the response and misses with the 100 ms deadline. Measure actual on-wire ownership with a passive capture if available. Record lock timeouts, register communication errors, budget denials, clipped or stale frames and skipped releases, including when optical acquisitions overlap a motion release.
4. Observe repeated quiet-to-motion and motion-to-quiet transitions and compare the valid sample sequence with the two-sample assertion and three-sample clearing rule. Verify one event increment per new assertion and correct event retention through reporter snapshots and failures. Use controlled lighting and ambient conditions to check that optical and environmental readings continue without new faults. Document heap and stack minima for the health and all three acquisition tasks. Stop acceptance if real contention prevents deadlines or sensor continuity and use the captured wait/group timings to diagnose the cause.
