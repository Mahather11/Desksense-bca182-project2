# Development environment verification

**Audit status:** Steps 1.4-1.7 software validation completed. Step 1.8 was run by the user with limited diagnostic hardware evidence; Step 1.9 reviewed the stored UART capture and reproduced the target build and host tests. COM5 enumeration is user-provided. SWD/upload transcript and exact physical board markings remain unverified in repository evidence.

## 1. Verified local tools

| Tool | Result | Status |
|---|---|---|
| Git | `git version 2.55.0.windows.5` | Verified |
| Python | Python 3.14.0 (`Python 3.14.0`) | Verified |
| PlatformIO Core | 6.2.0; ran successfully through `python -m platformio` | Verified |
| VS Code | 1.150.0, commit `c1c08d4bc39acf595a956a93846b9cd257d466af`, x64 | Verified |
| ST STM32 platform | ststm32 20.0.0 | Verified |
| STM32CubeF4 framework | framework-stm32cubef4 1.28.3 | Verified |
| ARM GNU toolchain | toolchain-gccarmnoneeabi 1.70201.0 | Verified |
| OpenOCD | tool-openocd 3.1200.7 | Verified |
| ST-LINK support | OpenOCD ST-Link target support is installed; COM5 VCP enumeration and diagnostic serial output are user-provided; no SWD/upload transcript was captured | Virtual COM enumeration verified; SWD target communication pending |

Standalone `pio` and `platformio` executables are not available on `PATH`. `python -m platformio` is the verified invocation method.

## 2. Relevant PlatformIO packages

Globally installed platform/package inventory:

- ststm32 20.0.0
- framework-stm32cubef4 1.28.3
- toolchain-gccarmnoneeabi 1.70201.0
- tool-openocd 3.1200.7
- tool-dfuutil 0.11 package
- tool-stm32flash 0.1.2 package
- tool-ldscripts-ststm32 0.3.0
- tool-scons 4.41101.0
- cppcheck 1.21100.230717
- CMSIS/STM32Cube-related packages as resolved by the ST platform
- 19 tool entries and 3 development platforms overall

PlatformIO Core reported 3 development platforms and 19 tools; no global project libraries are installed.

## 3. Board-definition availability

An exact `rt-spark`, `RT-Spark`, or Spark-1 board manifest was not found in the locally installed `ststm32` platform.

The following installed manifests are not equivalent to RT-Spark and must not be selected as a substitute without target-specific review:

| Candidate manifest | MCU | Flash | RAM field | STM32Cube | ST-LINK/debug |
|---|---|---:|---:|---|---|
| `black_f407zg` | STM32F407ZGT6 | 1 MB | 128 KB + CCM in linker | Yes | stlink, J-Link, CMSIS-DAP |
| `vccgnd_f407zg_mini` | STM32F407ZGT6 | 1 MB | 128 KB | Yes | stlink, J-Link, CMSIS-DAP |
| `olimex_e407` | STM32F407ZGT6 | 1 MB | 128 KB | Yes | stlink, J-Link, CMSIS-DAP |
| `olimex_h407` | STM32F407ZGT6 | 1 MB | 128 KB | Yes | stlink, J-Link, CMSIS-DAP |

The most suitable baseline for analysis is `black_f407zg` only because it matches ZGT6, 1 MB Flash, and an ST STM32F407 target. It is a different board. It must not be assumed compatible with HW1.1 clocking, pin routing, ST-LINK connection, RAM use, or peripherals. A future custom manifest would need to be separately approved and validated.

At the initial Step 1.4 audit, no `platformio.ini` or custom board manifest had been created. Step 1.5 later added the project-owned `desksense_hw11` environment and manifest; Step 1.9 reproduced its build successfully.

## 4. Proposed target manifest strategy

Historical Step 1.4 proposal; it was superseded by the Step 1.5 project-owned manifest and build. Physical board revision and broad hardware compatibility still require confirmation.

1. Confirm the exact physical board revision and MCU marking.
2. Prefer a validated custom board manifest for RT-Spark HW1.1 if no exact manifest is supplied.
3. Baseline analysis may use `black_f407zg` only as an MCU/linker starting point.
4. Future manifest fields must be reconciled against:
   - MCU `stm32f407zgt6`
   - Cortex-M4 FPU
   - 1 MB Flash
   - 128 KB ordinary SRAM
   - 64 KB CCM RAM
   - 8 MHz HSE
   - 32.768 kHz LSE
   - ST-LINK V2.1 SWD path
   - STM32Cube framework
   - HW1.1 peripheral pin mapping
5. Do not copy the generic board's LEDs, pins, oscillator assumptions, or upload configuration into RT-Spark without proof.

The exact future upload/debug protocol remains pending until ST-LINK is physically detected and the board is known to match the schematic.

## 5. STM32F407 and STM32Cube support

Locally installed STM32CubeF4 1.28.3 provides:

- CMSIS device header `stm32f407xx.h`, with `__FPU_PRESENT 1U`.
- GCC startup assembly `startup_stm32f407xx.s`.
- `system_stm32f4xx.c` implementing `SystemInit()`.
- STM32F4 HAL source modules, including GPIO, UART/USART, RCC, I2C, I2S, SPI, RTC, SD, FSMC/SRAM/NOR, DMA, Cortex, PWR, and others.
- HAL configuration template `stm32f4xx_hal_conf_template.h`.
- ZG linker script `STM32F407ZGTX_FLASH.ld`:
  - Flash: 1 MB at `0x08000000`.
  - Ordinary SRAM: 128 KB at `0x20000000`.
  - CCM RAM: 64 KB at `0x10000000`.
- SD and FSMC-capable HAL support.

The linker script assigns the initial stack at the end of ordinary RAM and can place the CCM-RAM `.ccmram` section separately. Ordinary SRAM and CCM RAM are not interchangeable:

- Ordinary SRAM is general-purpose and more suitable for DMA-accessible buffers.
- CCM RAM is not the same 128 KB ordinary SRAM and must not be assumed DMA-accessible or universally usable for peripheral buffers.
- All DMA buffers and DMA-linked structures require explicit address/access validation.

PlatformIO supplies the framework package, CMSIS, startup/linker assets, and framework build integration. DeskSense must explicitly supply:

- A copied and configured `stm32f4xx_hal_conf.h`.
- Board-specific `HSE_VALUE` set to `8000000U` in the future clock configuration.
- Board-specific RCC/SystemClock configuration for the verified 168 MHz or otherwise measured clock target.
- Any project startup/system initialization support required beyond the framework template.
- A board-specific link/startup configuration if a custom manifest is required.
- An upload/debug configuration matching the real onboard ST-LINK.

The STM32Cube template defaults to a 25 MHz HSE and must not be used unchanged for this board. This board-derived 8 MHz HSE requires a future project override.

## 6. FreeRTOS findings

The project uses the locally installed STM32CubeF4 1.28.3 framework package, which bundles FreeRTOS Kernel V10.3.1. The project-owned resolver verifies that version at build time and adds only these upstream sources:

- tasks.c, queue.c, and list.c
- portable/GCC/ARM_CM4F/port.c
- portable/MemMang/heap_4.c

The V10.3.1 kernel source header includes the MIT license grant and notice requirements. Kernel sources are built from the installed, pinned framework package and are not copied into the project. The Cortex-M4F port is the GCC hard-float port. FreeRTOSConfig_template.h was not used.

include/FreeRTOSConfig.h is project-owned and sets a 168 MHz CPU clock, 1 kHz RTOS tick, preemption, five priorities, a 16 KiB heap_4, dynamic task allocation, stack-overflow checking mode 2, and a malloc-failure hook. Mutexes, counting semaphores, and task notifications are enabled for the selected kernel API; this bootstrap does not yet create queues, semaphores, or mutexes. Software timers, event groups, co-routines, static task allocation, runtime statistics, and newlib reentrancy are disabled because no current bootstrap function uses them.

FreeRTOS owns SysTick, SVC, and PendSV through the Cortex-M4F port. HAL's 1 ms tick is separate and uses TIM6. src/hal_timebase_tim.c adapts ST's STM32CubeF4 1.28.3 TIM timebase template, retaining attribution and license notice. TIM6 runs at 1 MHz with ARR 999; its prescaler is derived from PCLK1 and the APB1 timer-clock multiplier. TIM6 interrupt priority is 15 and it calls no FreeRTOS API. TIM6 has no PWM output channels and is reserved for the HAL tick.

The two diagnostic tasks are compile-time bootstrap checks only: periods 250 ms and 1000 ms, priority 1, 192 StackType_t words (768 bytes) per task, and vTaskDelayUntil() periodic waits. The idle task uses the configured 128-word (512-byte) minimum stack. These stack allocations and task control blocks come from the 16 KiB FreeRTOS heap when the scheduler starts. They have not been observed at runtime.

Failure states are debugger-visible and fail-stop: HAL initialization, clock, HAL timebase, task creation, scheduler return, malloc failure, stack overflow, or assertion. A clock setup failure, including successful HSI fallback from the configured 168 MHz PLL path, halts before scheduler start so the static CPU-clock configuration is not used at an incompatible rate. The fault path disables interrupts and does not reset the MCU.

HAL_DMA_MODULE_ENABLED is present to satisfy STM32 HAL TIM declarations that include DMA_HandleTypeDef; this adds no DMA stream configuration, DMA transfer, or peripheral behavior. See FREERTOS_DESIGN.md for configuration and allocation details.

## 7. Debugger and serial-port detection

### PlatformIO device detection

`python -m platformio device list` completed successfully and now supersedes the earlier result. User-provided terminal evidence reports COM5 as `STMicroelectronics STLink Virtual COM Port (COM5)`, hardware ID `0483:374B`. This verifies virtual COM enumeration only.

### Windows operating-system detection

The previous read-only Windows PnP scan found no ST-LINK or virtual COM device. The later user-provided terminal update reports COM5. No new SWD communication or hardware revision check is implied.

### Serial ports

No COM ports were reported by the earlier `GetPortNames()` or pySerial checks. COM5 is now recorded from the user's actual `python -m platformio device list` output.

COM5 enumeration alone confirms only the virtual COM port. The separate user-provided serial captures demonstrate firmware output; the recovered Step 2.1 transcript records ST-LINK programming and verification. These records do not independently confirm the exact board revision. Sensor/peripheral operation beyond the Step 2.1 address probe remains untested.

## 8. Remaining hardware uncertainties

- Exact physical board revision.
- MCU marking and fitted HW1.1 module identity.
- AHT10 versus schematic U8 AHT21.
- RW007 firmware, boot-selection sequence, and SPI transport protocol.
- ST-LINK detection and firmware.
- Virtual serial-port route.
- Target-specific HSE/LSE startup and PLL configuration.
- Board upload/debug configuration.
- DMA memory accessibility and peripheral ownership.
- Target-specific pin alternate-function conflicts.

## 9. Missing dependencies

The Step 1.6 compile dependencies are available locally and were not installed or upgraded for this task. Remaining implementation/verification inputs are:

- Official board/module documentation and physical identification.
- Physical confirmation of pin mappings, clock startup, debugger access, and firmware execution.
- Verified sensor model and official datasheets.
- Verified RW007 firmware/protocol driver source for later phases.
- Application drivers, networking, backend, and dashboard dependencies when those later scopes are authorized.

## 10. Exact command results

The following read-only commands were run:

- `git status --short --branch`: clean repository state before documentation edits; branch `main`.
- `git --version`: 2.55.0.windows.5.
- `python --version`: 3.14.0.
- `python -m platformio --version`: 6.2.0.
- `python -m platformio system info`: PlatformIO 6.2.0, Python 3.14.0, Windows 11, three platforms, 19 tools.
- `python -m platformio pkg list --global`: listed ststm32 and STM32Cube/toolchain/debug packages.
- Earlier `python -m platformio device list`: completed with no devices; later user-provided output reports COM5 and is the current enumeration evidence.
- `python -m platformio boards stm32f407`: listed ZGT6 baselines and generic candidates; no RT-Spark/Spark-1 manifest.
- Earlier Windows PnP and serial enumeration reported no ST-LINK/COM port; this historical result was superseded by the user-provided COM5 VCP enumeration and later serial capture.
- python -m platformio run -e desksense_hw11: Step 1.6 clean rebuild passed; details in verification/evidence/phase1-step1.6-freertos-build.txt.
- python -m platformio run -t clean -e desksense_hw11: completed before the Step 1.6 clean rebuild.
- git diff --check: final result recorded in the task handoff.

## 11. Completed Step 1.5 implementation plan

Step 1.5 was completed through compile-only validation. Its implemented approach was:

1. Create a reproducible PlatformIO project shell only.
2. Select or validate a board manifest for `stm32f407zgt6`.
3. Use `framework = stm32cube`, without Arduino.
4. Add project-owned HAL configuration and 8 MHz HSE clock initialization.
5. Add the ZGT6 startup/linker configuration and explicit ordinary/CCM memory policy.
6. Add a Cortex-M4F FreeRTOS build only after kernel/license/version approval.
7. Add a minimal hardware bring-up target without sensor or network drivers.
8. Perform a build first, then separately obtain physical upload/debug approval and evidence.

## 12. Step 1.5 compile-only result

The project shell was created for `desksense_hw11` and compiled successfully with PlatformIO.

- Custom board manifest: `boards/desksense_rtspark_hw11.json`
- PlatformIO environment: `desksense_hw11`
- Platform: `ststm32@20.0.0`
- Framework: `stm32cube`
- STM32CubeF4: 1.28.3
- ARM GNU toolchain: 1.70201.0 (7.2.1)
- Linker: installed `STM32F407ZGTX_FLASH.ld`
- Startup: installed `startup_stm32f407xx.s`
- CMSIS system initialization: installed `system_stm32f4xx.c`
- FPU: Cortex-M4F hard-float ABI, `fpv4-sp-d16`

Clock calculations implemented:

- HSE: 8 MHz
- PLLM: 8 -> 1 MHz PLL input
- PLLN: 336 -> 336 MHz VCO
- PLLP: 2 -> 168 MHz SYSCLK
- PLLQ: 7 -> 48 MHz
- AHB: 168 MHz
- APB1: 42 MHz
- APB2: 84 MHz
- Proposed flash wait states: 5
- Proposed voltage scale: 1

The project HSE/PLL path has not been physically executed. On HSE/PLL failure, the implementation explicitly attempts a 16 MHz HSI fallback and otherwise reports a distinct fallback/HSE failure status. LSE/RTC initialization is not enabled.

Initial build attempts identified two local configuration issues:

1. HAL RCC required GPIO/assert/external-clock declarations, now supplied in the project HAL configuration.
2. Project objects used hard-float while the ELF link lacked the matching VFP ABI, resolved with project extra-script linker flags.

The first successful build and a separate clean rebuild both returned success.

- PlatformIO flash report: 3168 bytes of 1048576 bytes (0.3%)
- PlatformIO RAM report: 44 bytes of 131072 bytes (0.0%)
- ELF `text/data/bss/dec`: 3556 / 20 / 1572 / 5148 bytes
- ELF size: 139512 bytes
- BIN size: 3576 bytes
- Key symbols: `Reset_Handler`, `SystemInit`, `main`, `SystemClock_Config`, `SysTick_Handler`
- ELF ABI: Cortex-M4 Thumb-2, VFPv4-D16, hard VFP register arguments
- Arduino and FreeRTOS symbols: not found

No upload, erase, reset, SWD probe, or board execution was performed.
## 13. Step 1.6 FreeRTOS compile-only verification

The Step 1.5 baseline remains recorded above as historical evidence. Step 1.6 extends that shell with bundled FreeRTOS V10.3.1 GCC ARM_CM4F sources, a project-owned configuration, two periodic diagnostic tasks, fail-stop hooks, and a TIM6 HAL timebase separate from RTOS SysTick.

Build commands run:

- Initial Step 1.6 build: python -m platformio run -e desksense_hw11 - passed, warning-free after removing an unused local variable.
- Clean build: `python -m platformio run -t clean -e desksense_hw11` completed.
- Clean rebuild: python -m platformio run -e desksense_hw11 - passed, warning-free.
- Clean rebuild PIO report: RAM 16,788 / 131,072 bytes (12.8%); Flash 7,156 / 1,048,576 bytes (0.7%).
- ELF section inspection, ABI, vector symbols, and memory accounting are in verification/evidence/phase1-step1.6-freertos-build.txt.

This is compiler/linker verification only. No FreeRTOS task has been executed on the physical board and no upload, reset, debug probe, or peripheral test was performed.

## 14. Step 1.7 LED/UART diagnostics compile-only verification

Step 1.7 was built in the existing `desksense_hw11` environment with STM32CubeF4 1.28.3 and the bundled FreeRTOS V10.3.1 GCC ARM_CM4F port. The project HAL configuration enables the UART module. The installed Cube HAL API was inspected and used as shipped; UART configuration uses supported fields only.

Commands and results:

- `python -m platformio run -e desksense_hw11`: initial Step 1.7 build passed.
- Hardware-independent tests (PowerShell): set `$testExe = Join-Path $env:TEMP 'desksense_diagnostic_status_test.exe'`; run `gcc -std=c11 -Wall -Wextra -Werror -pedantic -I include src\diagnostic_status.c tests\diagnostic_status_test.c -o $testExe`; then run `& $testExe`. Passed, 13 formatting/boundary/tick-wrap checks.
- `python -m platformio run -t clean -e desksense_hw11`: passed.
- `python -m platformio run -e desksense_hw11`: clean rebuild passed in 4.78 seconds, no compiler warnings; PlatformIO RAM 17,308 / 131,072 bytes and Flash 12,200 / 1,048,576 bytes.
- ELF inspection: 149,140-byte ELF, 12,616-byte BIN, Cortex-M4 hard-float ABI, exactly one expected definition for each RTOS/TIM6 handler, HAL UART symbols, no Arduino setup/loop symbols. Full section and runtime-allocation estimates are in `verification/evidence/phase1-step1.7-led-uart-build.txt`.

Task A retains its 192-word stack. Task B uses 384 words (1,536 bytes), an increase of 768 bytes from Step 1.6 for formatting and UART diagnostics. The FreeRTOS heap remains 16,384 bytes. Runtime heap and stack margins are unknown until hardware execution.

During Step 1.7 software validation, no upload, flash, erase, reset, debug probe, or COM5 access was performed. The user later reported running the Step 1.8 procedure; its evidence and limitations are recorded in `verification/PHASE1_STEP1.8_HARDWARE_TEST.md` and `verification/PHASE1_FINAL_REPORT.md`.

## 15. Step 1.9 final review and reproduced verification

Read-only review used the committed project configuration and existing user-provided capture. No USB enumeration, COM5 access, debugger probe, reset, upload, erase, flash, dependency installation, or source-code change was performed during Step 1.9.

- `python -m platformio run -e desksense_hw11`: PASS; target STM32F407ZGT6, STM32CubeF4 1.28.3, FreeRTOS 10.3.1 GCC ARM_CM4F; RAM 17,308 / 131,072 bytes; Flash 12,200 / 1,048,576 bytes.
- Documented GCC host test: PASS, `diagnostic_status: 13 checks passed`.
- ELF inspection: ARM EABI hard-float, VFPv4-D16 and VFP-register argument convention; Reset_Handler/SystemInit, FreeRTOS SVC/PendSV/SysTick, and TIM6_DAC_IRQHandler symbols present. The CMSIS startup template declares Reset_Handler weak, as supplied by the framework.
- `platformio.ini` selects `upload_protocol = stlink`; the custom manifest lists ST-LINK among supported protocols. This is a configuration check only, not a new SWD/upload test.
- The raw serial file has 368 parsed records and SHA-256 `4c41c2d8033a6d4c5e1a20ecd9095bf658d39538abdf533954da809a7cf59e23`. Its count differs from the supplied summary of 320. Details and limitations are in `verification/PHASE1_FINAL_REPORT.md`.
