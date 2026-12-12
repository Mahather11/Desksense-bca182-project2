# Cold-start diagnostic boot record

## Purpose

The `desksense_step2_icm20608_coldboot` PlatformIO environment provides a bounded, boot-generated startup record without changing the 100 Hz sensor output, 100 ms acquisition target, or 1,000 ms readable summary period.

It is a separate diagnostic profile. It does not replace the published live-capture requirement until project acceptance is explicitly approved.

## Acceptance classification

- **Instructor requirement:** The assignment summary does not list startup UART banner or startup-I2C record retention as an explicit instructor requirement.
- **Project verification requirement:** The published Step 2.5 hardware procedure and Step 2.5 final report require live startup output for three cold boots.
- **Engineering recommendation:** The buffered record is a defensible supplement that survives COM5/monitor enumeration gaps.

The live-capture procedure remains the documented acceptance method. Buffered evidence is not live UART capture and is not automatically equivalent.

## Evidence semantics

Every record is printed with:

- `COLDBOOT_RECORD=BOOT_GENERATED_NOT_LIVE`
- chronological sequence
- HAL tick timestamp
- startup stage
- actual status
- stage details

Records are generated from reset flags and actual I2C/sensor operations. The image never hardcodes success. Failure stages are preserved.

## Recorded stages

1. Reset-cause flags.
2. I2C2 initialization.
3. Physical SCL/SDA/BUSY state.
4. Startup bus recovery, if entered.
5. Address probe.
6. WHO_AM_I result.
7. Identity check.
8. Sensor initialization and ready state.

Reset flags are read before clearing them. A reset record is initialized at every firmware boot.

## Storage and retrieval

The boot record uses a 32-entry bounded RAM ring:

- Chronological sequence numbers and HAL tick values are retained.
- Full buffer capacity is 32 entries.
- Overflow increments a counter and overwrites the oldest record.
- A dump line identifies `COLDBOOT_RECORD=BOOT_GENERATED_NOT_LIVE`.
- The record is dumped once sensor initialization completes.
- It is redumped every 30 seconds to improve retrievability after COM5 becomes available.

The periodic dump is separate from the one-second sensor summary and does not alter the sensor poll/acquisition target.

## Sensor behavior

The coldboot image retains:

- Internal sensor output at 100 Hz.
- Acquisition target at 100 ms.
- Readable summaries at 1,000 ms.
- Existing motion enter/exit thresholds and hysteresis.
- Existing bounded I2C2 startup recovery.
- Existing communication and sample validity reporting.

## Acceptance decision

The project owner authorizes buffered boot-generated startup evidence for project-level Step 2.5 acceptance. Live UART startup capture remains the original published method and remains valid as an alternative. It is not replaced by the amendment silently.

No instructor approval artifact was found in the repository or supplied evidence. If the formal submission is instructor-controlled, instructor approval must be documented separately before the instructor-facing acceptance record is closed.

As of Step 2.5F:

- The isolated implementation scope is closed.
- Three cold captures are retained as the replacement evidence package.
- Physical automatic I2C2 recovery remains INCONCLUSIVE.
- The coldboot image remains a diagnostic supplement for boot evidence, not proof of electrical timing or recovery.

## Physical evidence and limitations

Three supplied cold-start captures contain 183 complete summaries and 1,812 valid samples, zero invalid/communication errors, and six complete two-dump retrievals. This validates the buffered record in the fitted setup at the summary level.

The recorded reset-cause d0=1 means PINRST was set. It does not prove by itself whether the operator power cycle was a POR/BOR event or an NRST/pin event. Operator confirmation establishes the three USB power-cycle procedures; reset flags establish a pin-reset indication.

Capture C local metrics are 62 summaries, first timestamp 37,344 ms, last 98,344 ms, 61 seconds, 614 valid samples, 56 ten-sample windows and six nine-sample windows. Latest-sample acceleration magnitude is 1.026016129 g mean and gyroscope magnitude is 3.330629032 degrees/s mean.

No independent electrical clock, per-sample timing, I2C edge, or physical fault waveform was measured. Automatic I2C2 recovery is not verified by these captures because no genuine stuck-SDA state recurred.
