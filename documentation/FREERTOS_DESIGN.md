# FreeRTOS diagnostic bootstrap and Step 1.7 integration

**Current status:** Step 1.7 adds compile-only LED/UART diagnostics to the Step 1.6 scheduler. The Step 1.6 sections below retain the original configuration and memory report as history; the Step 1.7 addendum supersedes the task-stack and current memory figures. No board upload or physical runtime verification has occurred.

## Reproducible source selection

The desksense_hw11 PlatformIO environment uses ststm32@20.0.0, framework = stm32cube, STM32CubeF4 1.28.3, and the locally bundled FreeRTOS Kernel V10.3.1. scripts/add_freertos_sources.py resolves the framework through PlatformIO's package API (no developer-specific absolute path), checks tasks.c for the expected version, verifies all selected files exist, and adds only:

| Source | Purpose |
|---|---|
| tasks.c | Scheduler and task management |
| queue.c | Queue/mutex/counting-semaphore API implementation |
| list.c | Kernel list primitives |
| portable/GCC/ARM_CM4F/port.c | Cortex-M4F GCC context switch/port |
| portable/MemMang/heap_4.c | FreeRTOS heap allocator |

The FreeRTOS source headers provide the MIT permission grant, copyright notice requirement, and warranty disclaimer. Sources are consumed from the installed STM32CubeF4 package rather than copied into the repository. Timers, event groups, co-routines, and stream buffers are disabled and their implementation files are not selected.

## Kernel configuration

include/FreeRTOSConfig.h is project-owned and includes the target CMSIS device header. Important settings:

| Setting | Value | Reason/status |
|---|---:|---|
| configCPU_CLOCK_HZ | 168,000,000 Hz | Matches the configured HSE/PLL path. Startup halts if that path is not confirmed, including after HSI fallback. |
| configTICK_RATE_HZ | 1,000 Hz | 1 ms RTOS tick for bootstrap periods. |
| configMAX_PRIORITIES | 5 | Range for current diagnostic tasks and future design. |
| configMINIMAL_STACK_SIZE | 128 words | Idle task stack size: 512 bytes on this 32-bit target. |
| configTOTAL_HEAP_SIZE | 16,384 bytes | FreeRTOS heap_4 static allocation in .bss; task/TCB allocation occurs from this region at runtime. |
| Allocation policy | Dynamic only | Static allocation is disabled; dynamic allocation is enabled. |
| Stack failure detection | Mode 2 | Enabled with a fail-stop application hook. |
| Allocation failure | Hook enabled | vApplicationMallocFailedHook() records a fault and halts. |
| Mutexes, counting semaphores | Enabled | Kernel APIs are available via queue.c; this bootstrap creates none. |
| Task notifications | Enabled | Available for later task coordination; not used by bootstrap tasks. |
| Timers/event groups/co-routines | Disabled | No current bootstrap function uses them; kernel source selection stays minimal. |
| Runtime stats/newlib reentrancy | Disabled | No clock/statistics provider or newlib task context has been designed. |

NVIC priority grouping is set to group 4. The target implements four priority bits; the maximum syscall interrupt priority is 5 and the lowest/kernel priority is 15. The FreeRTOS port owns SVC, PendSV, and SysTick through the configured handler aliases.

## HAL and RTOS timebases

FreeRTOS uses SysTick as its 1 ms scheduler tick. HAL uses TIM6 as an independent 1 ms tick through src/hal_timebase_tim.c, adapted from the STM32CubeF4 1.28.3 stm32f4xx_hal_timebase_tim_template.c. The project file retains STMicroelectronics copyright and license-file attribution.

TIM6's counter clock is derived from PCLK1 and the APB1 timer multiplier. The implementation sets the timer counter to 1 MHz, ARR to 999, and interrupt priority to the configured lowest priority (15). Its ISR only clears the update condition and calls HAL_IncTick(); it does not call FreeRTOS APIs. Clock reconfiguration uses HAL_InitTick(). TIM6 is reserved for HAL timekeeping and has no PWM output channels.

HAL_DMA_MODULE_ENABLED is included in the project HAL configuration because HAL TIM declarations depend on DMA_HandleTypeDef. This is a type/header dependency only: no DMA stream, transfer, or DMA-based application behavior is configured.

## Diagnostic tasks and failure behavior

main() checks HAL_Init(), the 168 MHz system-clock status, HAL TIM6 timebase initialization, and both task-creation results before starting the scheduler. A clock setup error deliberately halts before scheduling so the static configCPU_CLOCK_HZ cannot be wrong after HSI fallback.

| Task | Period | Priority | Configured stack | Work |
|---|---:|---:|---:|---|
| diag250 | 250 ms | 1 | 192 words / 768 bytes | vTaskDelayUntil() and increment g_diagTask250msCount |
| diag1000 | 1000 ms | 1 | 192 words / 768 bytes | vTaskDelayUntil() and increment g_diagTask1000msCount |
| Idle task | Kernel-managed | 0 | 128 words / 512 bytes | FreeRTOS idle processing |

Task stacks and TCBs are dynamically allocated from the 16 KiB FreeRTOS heap when the scheduler starts. The configured task stack capacity totals 2,048 bytes (two 768-byte diagnostic stacks plus the 512-byte idle stack), before TCBs, allocator metadata, and runtime call depth. Stack high-water marks and remaining FreeRTOS heap are not available from compile/link evidence and must be measured on hardware.

Fault codes cover HAL initialization, system clock, HAL timebase, task creation, scheduler return, allocation failure, stack overflow, and assertion. Fault details are debugger-visible globals. The fail-stop path disables interrupts and loops; there is no reset, watchdog, UART logging, or peripheral action in this bootstrap.

## Memory report

Final clean build command: python -m platformio run -e desksense_hw11.

| Metric | Observed | Interpretation |
|---|---:|---|
| PlatformIO RAM | 16,788 / 131,072 bytes (12.8%) | .data + .bss; includes the 16 KiB FreeRTOS heap but not the linker-reserved C heap/initial MSP stack section. |
| PlatformIO Flash | 7,156 / 1,048,576 bytes (0.7%) | PlatformIO's section-pattern result; it counts .text, .rodata, and .data here. |
| firmware.bin | 7,572 bytes | Loadable binary file size, including vector table and other loadable sections. |
| ELF text/data/bss/dec | 7,540 / 24 / 18,312 / 25,876 bytes | GNU size classifications, not the same as the PIO RAM/Flash estimate. |
| ELF .data + .bss | 16,788 bytes | Ordinary SRAM data and zero-initialized state. |
| Linker ._user_heap_stack | 1,540 bytes | Reserves 512-byte C heap, 1,024-byte initial MSP stack, plus alignment; separate from FreeRTOS's 16 KiB heap. |
| Combined SRAM including linker reserve | 18,328 bytes | .data + .bss + ._user_heap_stack; leaves 112,744 bytes of the 128 KiB SRAM address region before future allocations/stack-depth needs. |

PlatformIO's reported 7,156 flash bytes are lower than the 7,572-byte BIN because its installed size parser does not count this ELF's .isr_vector (392 bytes), .ARM (8 bytes), init/fini arrays (8 bytes), and alignment padding as program usage. The BIN is the direct loadable-image size; neither number includes the raw ELF's debug/symbol metadata as flash contents. GNU size counts _user_heap_stack under BSS even though it is a linker reservation; do not add the dec total to PlatformIO RAM.

These are static build estimates. They do not establish runtime free heap or stack margin. See verification/evidence/phase1-step1.6-freertos-build.txt for clean build output and ELF symbols/sections.

## Verification boundary and next measurement

Compile/link verification confirmed the target ABI, selected kernel/port symbols, startup vector handlers, HAL timebase handler, and successful initial/clean builds. It did not run on the physical RT-Spark board. A separately authorized hardware test would need to inspect startup fault state, scheduler progress counters, task stack high-water marks, FreeRTOS free heap, and HAL/RTOS tick progression while confirming no peripherals are disturbed.

## Step 1.7 current diagnostic implementation

The application still uses two periodic FreeRTOS tasks and the existing TIM6 HAL timebase/SysTick RTOS timebase. Only the following diagnostic outputs are initialized: active-low red PF12 and blue PF11 LEDs, plus USART1 PA9/PA10 at AF7. The project HAL configuration enables the UART module; no UART interrupt or DMA is enabled. GPIO pins are configured from the documented hardware mapping and official STM32F407 datasheet, not inferred from a generic board.

| Task | Period | Priority | Current configured stack | Work |
|---|---:|---:|---:|---|
| diag250 | 250 ms | 1 | 192 words / 768 bytes | `vTaskDelayUntil()`, toggle red, increment Task A counter |
| diag1000 | 1000 ms | 1 | 384 words / 1,536 bytes | `vTaskDelayUntil()`, toggle blue, snapshot counters/clock ticks/free heap/task high-water marks, format one bounded UART record |
| Idle task | Kernel-managed | 0 | 128 words / 512 bytes | FreeRTOS idle processing |

Task B's stack increased by 192 words (768 bytes) from Step 1.6 to allow bounded status formatting and UART polling. The two application stacks total 2,304 bytes; with the idle stack, configured task-stack capacity is 2,816 bytes, before TCBs, allocator metadata, and runtime call depth. Tasks and TCBs are dynamically allocated from the unchanged 16 KiB FreeRTOS heap. Runtime free/minimum heap and stack high-water values are emitted for measurement, but remain unknown until the board is run.

The startup banner reports project/step, MCU, CubeF4/HAL/FreeRTOS versions, configured HSE/PLL values, active clock source/status, SYSCLK/HCLK/APB1/APB2, HAL TIM6 1 ms and FreeRTOS tick rates. Task records include RTOS/HAL tick values and wrap-safe unsigned deltas, task counts, current/minimum FreeRTOS heap, task stack high-water marks converted from words to bytes, and fault code.

USART1 uses 115200 baud, 8 data bits, no parity, one stop bit, and no flow control. `DiagnosticUart_Transmit()` rejects messages above 384 bytes and uses the HAL polling timeout of 50 ms. The task record capacity is fixed at 256 bytes and the startup banner buffer is statically allocated. Error/fatal paths do not transmit over UART; if GPIOF was initialized, the fail-stop path selects red ON and blue OFF using a direct BSRR write.

Current clean-build report: PlatformIO RAM 17,308 / 131,072 bytes and Flash 12,200 / 1,048,576 bytes. The FreeRTOS heap configuration remains 16,384 bytes. Task B adds 768 bytes of stack capacity relative to Step 1.6; actual heap margin and task stack margin are not established by compilation. See `verification/evidence/phase1-step1.7-led-uart-build.txt` for ELF sections, binary size, ABI, handler, and test results.

The formatter and unsigned tick-delta helper are hardware-independent and are covered by 13 host checks, including 32-bit wraparound. The manual test procedure is `verification/PHASE1_STEP1.8_HARDWARE_TEST.md`; it has not been run. Do not infer physical LED polarity, UART routing, oscillator operation, scheduler execution, or runtime memory margin from these software results.
