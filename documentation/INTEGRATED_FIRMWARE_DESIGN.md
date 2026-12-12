# Step 2.6B integrated firmware foundation

**Status:** Software-verified foundation only. No sensor tasks, I2C2 mutex, snapshot queues, production reporter, COM5 operation, upload, or hardware execution are included.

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

The integrated build reports 33,408 bytes of PlatformIO RAM usage after mutex integration. This includes the 32 KiB heap plus normal static data and FreeRTOS allocations rather than a 32 KiB application-only allocation.

## Implemented foundation

The integrated main performs:

1. HAL initialization.
2. Board LED initialization.
3. 168 MHz HSE/PLL system-clock setup.
4. TIM6 HAL timebase initialization.
5. USART1 initialization.
6. Startup identification banner.
7. One foundation task creation.
8. Scheduler startup.
9. One-second heap, stack, uptime, and fault health reporting.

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

No sensor, I2C2, snapshot, or recovery behavior is implemented in this foundation.

## Preserved future constraints

- Environmental acquisition remains on independent PE0/PE1 software I2C.
- AP3216C and ICM20608 remain hardware I2C2 users and require a later shared-bus policy.
- The AHT10/AHT21 model remains unconfirmed.
- AP3216C lux scaling remains provisional.
- Physical I2C2 stuck-bus recovery remains INCONCLUSIVE.
- Production motion/deadline, snapshot, mutex, and queue behavior remain pending.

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
