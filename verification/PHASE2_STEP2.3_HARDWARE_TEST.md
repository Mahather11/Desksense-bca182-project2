# Phase 2 Step 2.3 hardware I2C2 probe

**Step 2.3C result** — PASS. The operator’s saved capture shows successful I2C2 initialization, both pins high at idle and first-attempt ACKs at 0x1E, 0x68 and 0x10 after a reported manual reset. The example below remains illustrative. [Actual evidence and closure](PHASE2_STEP2.3_FINAL_REPORT.md)

## Objective and setup

Verify the I2C2 controller initializes at 100 kHz target and that each of the three documented addresses responds on the RT-Spark Spark-1 HW1.1 board. The probe uses PF1 SCL and PF0 SDA, AF4 open-drain with the board's external pull-ups. Both lines should be high at idle. No external wiring is needed. Check idle from the diagnostic first. Scope measurements, if separately available, can confirm electrical levels and actual timing.

## Manual commands

From the repository root, close any open serial monitor before upload. Use the board's ST-LINK connection. Both profiles inherit `upload_protocol = stlink`. Upload replaces the current application image.

~~~powershell
python -m platformio run -e desksense_step2_i2c2_probe
python -m platformio run -e desksense_step2_i2c2_probe -t upload
python -m platformio device monitor -e desksense_step2_i2c2_probe -p COM5 -b 115200
~~~

The image probes once per boot. If the monitor attaches after the banner, use the board's reset button while the monitor is open. Capture the complete banner through the summary. Close the monitor with Ctrl+C.

## Illustrative success

~~~text
DeskSense PHASE2-STEP2.3 hardware I2C2 diagnostic
I2C2_INIT=OK SCL=PF1 SDA=PF0 AF=4 MODE=OPEN_DRAIN
BUS_CLOCK_TARGET=100000 PCLK1=42000000
I2C2_IDLE=OK scl_high=1 sda_high=1 busy=0
PROBE address=0x1E candidate=AP3216C attempts=1 result=ACK
PROBE address=0x68 candidate=ICM20608-G attempts=1 result=ACK
PROBE address=0x10 candidate=ES8388 attempts=1 result=ACK
SUMMARY attempted=3 ack=3 failed=0 skipped=0
~~~

`attempted` counts addresses with at least one HAL call. The `attempts` field on each line counts HAL calls for that address. Zero means initialization or the bus check prevented a call. Two attempts followed by `ACK` meets the address criterion. `NOT_READY_OR_ERROR` means the HAL did not establish a response or a definite NACK. `NACK` requires explicit HAL evidence. `BUSY`, `LINES_LOW`, `TIMEOUT`, `BUS_ERROR` and `ARBITRATION_LOST` are distinct results. For the complete meanings, see [I2C2 design](../documentation/HARDWARE_I2C2_DESIGN.md).

## Acceptance and recovery

| Address | Independent acceptance criterion |
|---|---|
| 0x1E, AP3216C candidate | Its own line reports `ACK` after one or two calls. |
| 0x68, ICM20608-G candidate | Its own line reports `ACK` after one or two calls. |
| 0x10, ES8388 candidate | Its own line reports `ACK` after one or two calls. |

- **PASS** requires successful initialization, high idle lines, all three ACKs and a matching summary. This verifies address-level communication.
- **PARTIAL** means initialization and idle are valid and one or two addresses ACK. Retain each individual result and the summary.
- **FAIL** means firmware initialization or idle checks fail, no address ACKs, or the observed output contradicts the diagnostic contract. An incomplete terminal capture is insufficient evidence. Capture a full run before deciding.

If a candidate fails, record the first capture and try one manual reset with the monitor open. For persistent failure, record the affected address, exact status, attempts and bus state. Confirm the PCB revision and consult the documented address-select and interface modes before any follow-up. If both lines read high but BUSY stays asserted or a START times out, capture the failure and review the I2C errata. If a line stays low, inspect the onboard pull-up network and the power condition. The diagnostic performs no automatic clock pulses or register writes.

Save the upload verification output and full serial capture as separate evidence files. Record date, board revision, environment, commit and repeatability. Keep the original locally and redact personal prompts, serial identifiers and credentials before sharing. Example output belongs in this procedure only. The three candidates remain identities to verify with later measurements or model-specific checks.

## Restore the verified environmental diagnostic

Close the serial monitor and run these commands manually if restoration is needed.

~~~powershell
python -m platformio run -e desksense_step2_env -t upload
python -m platformio device monitor -e desksense_step2_env -p COM5 -b 115200
~~~
