# Verification

## Measured geometry and maximum translation speed, 30 November 2026

Set wheelbase to the supplied 270 mm and track to 190 mm; orbit and center-spin
now use wheel coordinates x=±135 mm, y=±95 mm. Straight and sideways movements
target MAX_WHEEL_SPEED_MM_S (500 mm/s), with a separate 300 mm/s² acceleration
so even the 600 mm crabwalk reaches its target speed. Orbit, diagonal, spin,
and individual tests retain their previous speed/acceleration settings. Native
firmware and locked suites passed. Orbit/spin vector checks cover all four wheels
with the measured geometry; button movement tests verify every wheel reaches
500 mm/s in forward and crabwalk before the shared stop. No physical test or
upload performed; measured steering calibration remains necessary.

## Rear polarity correction, 30 November 2026

Following the observed forward front wheels and backward rear wheels, flipped
RL/M3 and RR/M4 from their previous settings. Motor and encoder signs are now
{1,-1,-1,1} in FL/FR/RL/RR order. Front settings and steering are unchanged.
Native firmware and locked suites passed, including explicit signed driver bytes
for all four nonzero channels, individual direction checks, four button paths,
and orbit/spin geometry. No upload or physical test performed.

## Right-side polarity correction, 30 November 2026

Reversed FR/M2 and RR/M4 globally with MOTOR_SIGN={1,-1,1,-1} following the
reported opposing wheel directions in straight and crab movement. Set encoder
signs to the same pattern, assuming raw encoder direction follows signed driver
commands. Native firmware and locked suites passed, including exact signed
driver bytes, four isolated forward checks, all four button movements, orbit/spin
vectors, shared stopping, and stall detection. Physical encoder polarity still
needs confirmation; no upload or hardware test performed.

## Longer travel and direction checks, 30 November 2026

Increased straight travel from 600 to 1,200 mm and sideways travel from 150 to
600 mm. Added CHECKFL/CHECKFR/CHECKRL/CHECKRR: straight steering and only the
named motor forward at 50 mm/s for 100 mm. Native firmware and locked suites
passed, including all four isolated checks completing, zero other motor outputs,
straight steering, and the 50 mm/s peak. Existing orbit/spin vector and four-button
completion checks passed with the new distances. Physical motor and steering
signs remain unverified; opposite left/right signed drive speeds are expected
for center spin with the configured steering range. No upload or hardware test.

## Shared wheel stop, 30 November 2026

Normal movement now keeps all driven wheels at their planned speed ratios until
every distance target is reached, then stops all channels together. Previously
each wheel ramped toward zero independently after its own target, which could
resist the remaining wheels during orbit or center rotation. Stall checking
continues for every driven wheel even after its target is reached. Native
firmware, locked-configuration, and calibration suites passed. Regression checks
force FL to report its orbit target early, verify coordinated commands and the
shared stop, and freeze that FL encoder to verify the stall fault stops all motors.
An early wheel can exceed its distance target while waiting for the others;
this is a shared completion rule, not wheel-position feedback synchronization.
No upload or physical test performed; installation polarity remains unverified.

## Orbit direction investigation, 30 November 2026

Added regression checks for all four orbit and center-spin wheel vectors from
three starting steering poses. Checks reconstruct wheel velocity from steering
angle and signed drive speed, compare against tangents to the intended rotation
center, and verify mapped driver commands including integer rounding. Native
firmware and locked-configuration suites passed. STATUS now includes each
wheel's motor connector, servo output, and target speed for bench diagnosis.
No motion signs were changed: the reported physical FL/RR conflict cannot be
attributed to motor polarity or steering polarity without observing the wheels.
These tests do not establish physical steering angles or drive directions.

## Four button movements, 30 November 2026

Successive accepted button presses now run FORWARD, LEFT (crabwalk), ORBIT,
and SPIN (counterclockwise about the truck center), then repeat. The motor
mapping remains FL=M1, FR=M2, RL=M3, RR=M4. Native firmware and locked-configuration
suites passed. Button coverage completes all four paths and a fifth forward
path, verifies stopped drive outputs after completion, checks busy presses do
not advance the cycle, and covers held presses, debounce, STOP followed by the
next movement, and locked/faulted presses. No upload or physical test performed.

## Button servo-only sweep, 30 November 2026

Each accepted D2 button press now runs TESTSERVO instead of alternating FORWARD
and ORBIT. All four steering servos sweep 0° → 180° → 90° center once while
drive motors remain stopped. Native firmware, locked-configuration, and
calibration suites passed. Button checks cover repeated sweeps, all four drive
outputs remaining zero throughout, synchronized servo angles, reaching 180°,
returning to center, operation without encoder feedback, debounce, held-button
startup, no repeat while held, ignored busy/locked/faulted presses, and STOP.
No upload or physical hardware test was performed.

## Automatic configuration, 29 November 2026

Removed the runtime CONFIRM requirement. Valid hardware configures automatically
at boot and waits for an explicit button press or movement command. STOP cancels
the current movement and permits a fresh command without confirmation. Faults
remain latched until reset; invalid/unconfirmed hardware settings remain locked.
CONFIRM remains accepted as an optional legacy command. Native firmware, locked
configuration, and calibration suites passed, including automatic readiness,
held-button startup, STOP followed by a new button movement, and latched faults.
No new AVR build, upload, or physical test was performed.

## OrboTruck NEW integration, 29 November 2026

Merged the archive's debounced D2 button control into the current firmware,
preserving TESTSERVO and the existing local hardware configuration. Button
presses alternate FORWARD and ORBIT after serial CONFIRM. Native g++ firmware,
locked-configuration, and calibration suites passed. New checks cover button
pull-up setup, a button held during boot, contact bounce, both completed paths,
no repeat while held, ignored busy/locked/faulted presses, and no queued start
after rearming. Existing servo sweep tests also pass. `git diff --check` passed.

No new Arduino/AVR build, upload, or physical hardware test was performed for
this integration; the build sizes below describe previous versions.

## Servo-only sweep, 29 November 2026

Added `TESTSERVO`: all four steering servos sweep 0° → 180° → 90° center
once, with every drive speed held at zero. Native firmware, locked-configuration
(compiled with `-DORBOTRUCK_HARDWARE_CONFIRMED=false`), and calibration suites
passed. New checks cover the trajectory, center pulses, no automatic repeat,
operation without encoder feedback, blocked starts, STOP during settling and
running, and communication faults. `git diff --check` passed.

The installed Arduino CLI compiled OrboTruck for `arduino:avr:uno` with Arduino
AVR Boards 1.8.8: 18,076 / 32,256 bytes flash and 937 / 2,048 bytes static RAM.
No upload or physical hardware test was performed.

## Motor 1 sweep, 16 November 2026

Added `TESTM1` coverage for locked starts, initial steering at zero drive speed,
linear outbound/return angle and speed commands, 180-degree/50-percent peaks,
other motors stopped and other servo outputs disabled, one-shot completion,
STOP during settling and running, frozen encoders, and a steering-write failure
while driving. Native WSL g++ firmware (58 assertions), locked-configuration,
and calibration suites passed. `git diff --check` passed.

Arduino CLI compiled OrboTruck for `arduino:avr:uno` using the installed toolchain:
17,412 / 32,256 bytes flash and 927 / 2,048 bytes static RAM. No upload or physical
motor test was performed. The sweep's 0–180-degree labels correspond to calibrated
-90 to +90 wheel angles, and speed percentage uses the configured linear-speed maximum.

## Inland KS0065 update

The build sizes and AVR emulator results below describe the earlier direct-GPIO
servo version; they have **not** been re-established for the Inland update.
No AVR compiler or Arduino CLI is installed in the current Linux workspace.
The updated firmware, shipped lock checks, and new calibration tests passed
with native g++ and mock peripherals. This checks control flow and PCA9685
register transactions, not AVR compatibility, electrical operation, or mechanics.

New checks cover disabled outputs on startup, prescale and microsecond conversion,
invalid channels/pulses, missing servo board at boot and arming, failed steering
writes preventing motion, calibration OFF clearing old pulses, and calibration
faults remaining latched until reset.

From the repository root, reproduce the native checks (each command must exit 0):

```sh
g++ -std=c++11 -DHOST_TEST -Iverification/mocks verification/firmware_tests.cpp -o /tmp/orbo-firmware-tests
/tmp/orbo-firmware-tests
g++ -std=c++11 -DHOST_TEST -DORBOTRUCK_HARDWARE_CONFIRMED=false -Iverification/mocks verification/locked_tests.cpp -o /tmp/orbo-locked-tests
/tmp/orbo-locked-tests
g++ -std=c++11 -Iverification/mocks verification/calibration_tests.cpp -o /tmp/orbo-calibration-tests
/tmp/orbo-calibration-tests
cmp OrboTruck/src/Steering/ServoBoard.h ServoCalibration/src/Steering/ServoBoard.h
```

The adapter is included identically in both sketch folders so each remains
self-contained in Arduino IDE builds. Keep both copies synchronized.
The AVR firmware suite now contains 49 assertions; the native HOST_TEST build has one additional assertion for the stall diagnostic output (50 total). The locked suite still has 3.
Before uploading, verify both sketches using Arduino AVR Boards for Uno R3.

## Encoder repeated-start correction

Compared `YahboomDriver::read16` with `Arduino/IIC/bsp_motor_iic.cpp` in [Yahboom’s public code archive](https://drive.google.com/file/d/1eXUz93IUhEvy_z--nTjDqPhZ4SX54cfX/view), linked from the manufacturer tutorial. Their `i2cRead` uses `Wire.endTransmission(false)` before `Wire.requestFrom`; our adapter previously sent STOP. Updated the adapter to match. The mock now requires the combined register-selection/read transaction, and tests cover both rejected STOP-separated selection and successful repeated-start reading. This models the expected transaction, not a measured physical board response.

Native firmware, locked-configuration, and calibration suites passed. Restoring the old STOP-based read in a temporary copy causes the firmware suite to fail (regression verified). No AVR build or physical motor test was available; whether this resolves the reported zero encoder readings requires a new upload and bench test.

## Stall diagnostics update

Native firmware and locked-configuration tests passed after adding stall details. Checks cover stopping all channels before diagnostic output, retaining the pre-stop commanded speed in that output, and a 500 mm/s individual test faulting before reaching its target when encoder counts remain frozen. The ordinary individual test still reaches 500 mm/s and completes with simulated encoder feedback. The lock suite is compiled with `-DORBOTRUCK_HARDWARE_CONFIRMED=false` because the local hardware configuration has already been enabled by the user. No new AVR build or physical hardware test was performed.

## Results, 12 November 2026

| Check | Result |
|---|---|
| Arduino Uno R3 target, default locked configuration | Compiled: 14,612 / 32,256 flash bytes; 970 / 2,048 static RAM bytes |
| Arduino Uno R3 target, confirmation macro enabled | Compiled: 15,392 / 32,256 flash bytes; 970 / 2,048 static RAM bytes |
| Steering-only calibration sketch, Uno R3 | Compiled: 4,010 / 32,256 flash bytes; 278 / 2,048 static RAM bytes |
| Actual firmware + motion logic, emulated ATmega328P with mock peripherals | 39 / 39 assertions passed |
| Shipped configuration lock, emulated ATmega328P | 3 / 3 assertions passed |

Build environment: Arduino AVR Boards **1.8.8**, Servo **1.3.0**, Wire **1.0**, AVR-GCC **15.2.0 x64**, Universal Ctags **6.1.0**, Arduino CLI from the installed Arduino IDE. The installed stock 32-bit AVR-GCC/ctags executables could not launch in this Windows environment (DLL relocation error). A separate 64-bit toolchain was used with CLI path overrides. The installed Arduino toolchain was not replaced. This establishes an actual ATmega328P firmware build, but is not a claim that the stock GCC 7.3 toolchain was successfully exercised here.

Both `.ino` entry files intentionally contain only comments. Their neighboring `.cpp` tabs contain setup/loop and compile as ordinary Arduino sketch source. This also avoids dependence on Arduino's automatic function-prototype generation.

The armed build leaves **1,078 bytes** beyond static allocations for stack and runtime needs. This is a compiler allocation report, not a measured worst-case stack watermark. The firmware uses fixed buffers and no Arduino String allocation.

## What the emulator checks

Tests include forward/reverse/sideways/diagonal vectors, retained zero-speed angle, rejected unreachable steering, equivalent-angle drive reversal, shortest steering selection for tested cases, encoder counter wraparound, bounded speed ramps, configured wheel mapping, speed byte order, little-endian float diameter, accumulated encoder reconstruction, orbit wheel-vector geometry, one-wheel commissioning completion, and the complete seven-segment sequence reaching stopped/ready state.

Fault scenarios cover a stalled wheel, wrong-direction/unreasonable encoder movement, a segment timeout, failed I²C writes, short encoder reads, latched faults after communication recovery, STOP disarming, blocked starts, an overlong serial command, and CRLF input. A separate build with the shipped false confirmation macro verifies that CONFIRM and START cannot enable motion.

The tests compile the **actual Firmware.cpp and Motion.h** to AVR machine code and execute it using **avr8js 0.21.0**. Serial, time, Servo, and Wire are mocks; encoder motion is an ideal synthetic response to commanded wheel speed. These tests do not validate electrical I²C timing, the physical driver firmware, its real control-loop tuning, servo mechanics, supply behavior, or real-world path accuracy. The actual Wire library's timeout implementation is compiled in the production build but not electrically fault-injected here.

## Reproduce

In Arduino IDE, open the corresponding `.ino` folder and click Verify. For CLI with a normal working Arduino installation:

```powershell
arduino-cli compile --fqbn arduino:avr:uno path/to/OrboTruck
arduino-cli compile --fqbn arduino:avr:uno path/to/ServoCalibration
```

For the emulator, install Node.js, an AVR compiler containing avr-g++, avr-objcopy and avr-nm, then run from the verification folder:

```powershell
npm install
./run-tests.ps1 -AvrBin 'C:/path/to/avr-toolchain/bin'
```

Expected assertion totals for the updated AVR suites: **49** and **3**, with empty failed arrays. The helper writes intermediate AVR test binaries under verification/build. These are tests, not files to upload to the truck.

No physical truck, servo, motor, driver, or battery was tested. Use README.md's staged commissioning procedure before powered operation.
