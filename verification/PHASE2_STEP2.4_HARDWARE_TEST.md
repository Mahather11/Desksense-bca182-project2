# Phase 2 Step 2.4 AP3216C hardware test

**Step 2.4C result** — PASS for the isolated acquisition, preliminary response, continuity and reset scope. The historical ST-LINK transcript records verification success, and the operator confirmed the physical light/proximity actions and reset. The standalone light log was not saved. [Actual evidence and statistics](PHASE2_STEP2.4_FINAL_REPORT.md)

## Manual commands

Run from the DeskSense repository root. The upload target uses the configured ST-LINK protocol and replaces the current application. Close any existing monitor before uploading.

~~~powershell
python -m platformio run -e desksense_step2_ap3216c
python -m platformio run -e desksense_step2_ap3216c -t upload
python -m platformio device monitor -e desksense_step2_ap3216c -p COM5 -b 115200
~~~

## Expected output

Capture from the banner. The example below describes expected output and uses placeholders for settings and readings.

~~~text
DeskSense PHASE2-STEP2.4 AP3216C diagnostic
ADDRESS=0x1E
I2C2_INIT=OK SCL=PF1 SDA=PF0 BUS_CLOCK_TARGET=100000
I2C2_IDLE=OK scl_high=1 sda_high=1 busy=0
PROBE=ACK attempts=1
SENSOR_INIT=OK mode=0x03 ALS_RANGE=<code> ALS_CAL=<byte> PS_CFG=<byte> PS_MEAN=<byte> PS_WAIT=<byte>
ALS_CONVERSION_PROFILE=REV086_PROVISIONAL first_wait_ms=200 poll_ms=1000
seq=1 uptime_ms=<tick> als_valid=<0|1> als_raw=<counts|NA> lux=<estimate|NA> als_full_scale=<0|1|NA> ps_valid=<0|1> ps_raw=<counts|NA> ir_valid=<0|1> ir_raw=<counts|NA> object_detected=<0|1|NA> ir_overflow=<0|1|NA> ps_overflow=<0|1|NA> als_status=<status> ps_status=<status> ir_status=<status> error=<status>
~~~

A successful channel can read zero. `lux=NA` alongside valid ALS counts can mean retained calibration is non-unity or the raw ADC is at full scale. IR or PS overflow can invalidate its channel independently. `object_detected` is a threshold flag and is informational. Device counts are the basis for response testing. The per-channel status preserves transport or response errors. Configuration or mode errors stop initialization or invalidate sampling until a fresh initialization. See the [design and error policy](../documentation/AP3216C_DESIGN.md).

## Test and capture procedure

1. Use normal indoor light and the onboard hardware without external wiring. Record board revision, firmware profile, commit, and test conditions. Place the board on a dry nonconductive surface. Keep liquids, heat, intense illumination and contact with the PCB out of the setup.
2. With distance and scene otherwise fixed, record a stable ALS baseline. Temporarily shade the sensor without touching it. Restore room light and compare several valid ALS raw readings for repeatable downward and upward responses. Record overflow and full-scale flags.
3. Under steady room lighting, bring a dry nonconductive target toward the sensor and withdraw it without touching the PCB. Keep target material and orientation consistent. Repeat the movement and compare PS raw readings and validity at each position. Record IR values and overflow. An unchanged object flag alone is inconclusive because the profile retains default or existing thresholds.
4. With the setup stable, save at least two minutes between the first and last readings based on `uptime_ms`. Check sequence continuity, nominal one-second cadence, validity and error counts. This is a preliminary isolated run.
5. With the monitor open, press the physical reset button once. Capture a fresh banner, probe, configuration readback and resumed measurement. Separate pre-reset and post-reset records in the analysis.
6. If a reference lux meter is available, compare under steady indoor illumination with comparable angle and distance. Record meter model, placement, tolerance and readings. Treat differences as diagnostic comparison.
7. Save upload and serial output separately. Preserve exact originals locally and remove personal paths, credentials and unique hardware identifiers from any public copies. Record actual conditions and outcomes alongside the capture.

## Acceptance

- **PASS** requires successful bus init, idle check, 0x1E ACK and verified mode 3. Valid ALS and PS data must respond repeatably to their separate stimuli. Confirm valid IR sampling in ordinary conditions, the two-minute sequence, explicit invalid-value handling when relevant, and resumed acquisition after reset. A provisional or unavailable lux estimate can coexist with successful raw ALS verification.
- **PARTIAL** covers a working bus and valid readings with a missing response, missing IR evidence, incomplete two-minute interval or incomplete reset capture. Record the specific gap.
- **FAIL** covers failed bus or sensor initialization, persistent invalid channels under normal conditions, missing expected ALS/PS response in a complete controlled test, or measurements reported as valid despite a documented invalid condition. Save the failure before considering any reconfiguration.

## Restore the previous I2C2 diagnostic

Close the monitor. The Step 2.3 profile restores the address-only diagnostic.

~~~powershell
python -m platformio run -e desksense_step2_i2c2_probe -t upload
python -m platformio device monitor -e desksense_step2_i2c2_probe -p COM5 -b 115200
~~~
