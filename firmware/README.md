# Crankcase pressure gauge firmware

M01 established a synthetic interactive gauge on the N16R8 development board and GC9A01 display.
M02 adds live sensor acquisition and connects it to the Gauge, Trend, Min/Max, and Settings pages.
The Settings page implements an explicitly confirmed, saved atmospheric zero offset. The first FTP
sensor atmospheric check reached the ADS1115 through the assembled RC filter, but controlled
pressure/vacuum characterization and calibration remain incomplete. The live firmware uses the
documented 1.500 V family reference until a confirmed zero is saved; status boundaries are
provisional and are not validated engine limits. The Windows Unity host suite passes 40/40 tests;
native Linux verification remains pending.

M01 established the display, interaction, and software boundaries; M02 now extends those boundaries
toward physical measurement. The [M01 feature documents](docs/features/M01-interactive-display-button/)
record scope, research, architecture, plan, and phase evidence. The [LVGL/GC9A01 exploratory
spike](experiments/lvgl-gc9a01/README.md) remains a separate learning reference; the maintained
implementation is under `src/` and `lib/`. The graphics selection is recorded in [ADR 0001](docs/decisions/0001-m01-graphics-stack.md).

Firmware work follows the [Codex spec-driven development workflow](docs/developing-with-codex/README.md)
and [coding standards](docs/coding-standards.md). The [milestone register](docs/milestones/README.md)
records M00 development foundations, M01 interactive display/button work, M02 live measurement,
and M03 XIAO firmware parity. PlatformIO targets ESP32-S3 with Arduino. The live application is
shared by the N16R8 bench carrier and XIAO ESP32-S3 through explicit compile-time board profiles.

## How the firmware is organized

`setup()` and `loop()` are entry points supplied by the Arduino framework. `setup()` initializes
the button, display, and event queue once. `loop()` repeatedly handles queued gestures, records
elapsed-time trend samples, and services display animations. One FreeRTOS task polls the button
because an SPI display refresh can occupy the loop task long enough to miss short presses. It sends
only gesture values through a bounded queue; the loop task remains the sole owner of gauge-session
state and LVGL calls.

| Code | Responsibility |
|---|---|
| `src/main.cpp` | Single composition point; selects live or synthetic source from the explicit PlatformIO environment and renders through the shared display adapter. |
| `src/adc_voltage_bench_main.cpp` | Phase 3 acquisition-only entry point; reports ADS1115 codes and calculated A0 voltage. |
| `src/board/` | Compile-time N16R8/XIAO pin profiles, common peripheral settings, and the shared Arduino `Wire` adapter. |
| `src/measurement/` | Checked ADS1115 register driver, acquisition state machine, and [learning notes](src/measurement/README.md). |
| `src/input/` | Converts BetterButton's GPIO event codes to the shared gesture type. |
| `src/display/` | Uses LVGL for screens/widgets/animation and LovyanGFX for SPI panel setup/pixel transfer. |
| `lib/gauge-core/` | Hardware-independent C++ rules for demo pressure bands, session state, timed history, extrema, and gestures. |
| `lib/better-button/` | Project-authored button gesture library with its source revision and MIT license. |
| `test/test_gauge_core/` | Unity tests for hardware-independent gauge rules. |
| `test/test_ads1115/` | Fake-I2C Unity tests for ADC configuration, conversion, and acquisition faults. |

PlatformIO selects the ESP32 platform, Arduino framework, compiler, and libraries in
[`platformio.ini`](platformio.ini). Arduino supplies embedded startup, GPIO, and time APIs. FreeRTOS
is the task/queue scheduler included by ESP32 Arduino. LVGL is the graphics toolkit; LovyanGFX is
the hardware display driver. Unity runs the core and fake-I2C tests on the development computer,
without communicating with the physical ADC, display, or button.

## Getting started

Open `firmware/` in VS Code and use the PlatformIO extension to build or upload an explicit
environment. The [development environment guide](docs/development-environment.md) explains native
Windows/Linux setup, VS Code and CLI workflows, serial-port selection, and host tests. Run
`pio run -e n16r8` or `pio run -e xiao` for the shared live sensor-to-display application on the
selected controller, `pio run -e n16r8_demo` for the sensor-free M01 synthetic demo, or
`pio run -e n16r8_adc` for N16R8 ADC voltage-only bring-up. Upload the matching target explicitly
with `pio run -e <environment> -t upload`.

The hardware-independent [gauge core](lib/gauge-core/README.md) and ADS1115 state machine have a
PlatformIO `native` test environment. With a host GCC toolchain installed, run `pio test -e native`;
the fake register bus covers software outcomes but does not exercise physical I2C, analog voltage,
GPIO, the display, or ESP32/FreeRTOS integration.

See [A01: overall gauge architecture](../hardware/architecture/gauge-system.md) for acquisition, controller, display and control boundaries, and [A04: PCV system overview](../hardware/architecture/pcv-system.md) for the pressure being observed. Both are planned-system drafts, not verified hardware configurations.

See [A03: pressure measurement signal chain](../hardware/architecture/measurement-system.md) for acquisition/calibration responsibilities, fault handling and separation of peak capture from display smoothing.

Use [P01: bench-board interface](../hardware/pinouts/esp32-s3-devkit.md) and the [W01 controller table](../hardware/wiring/bench/generated/connections.md#proposed-controller-assignments) for the N16R8 mapping. W01 remains the bench connectivity authority.

Use [P02: XIAO interface](../hardware/pinouts/xiao-esp32s3.md) and the [L04 XIAO socket crosswalk](../hardware/wiring/bench/protoboard/xiao-controller-addon.md) for its alias/GPIO mapping and carrier destinations. The firmware profile matches those assignments; exact PCB revision, regulator current margin, and a broader wiring audit remain open.

## Board configurations

The [Wokwi bench illustration](../simulation/wokwi/README.md) documents intended hardware connections with original visual placeholders where no functional model is selected. It is not a runnable project simulation. When simulation support is introduced, point Wokwi at real build outputs, identify synthetic inputs, and keep W01 wiring decisions authoritative; visual stubs do not establish device behavior or physical compatibility.

Use explicit build-time configurations for the N16R8 development board and standard XIAO ESP32-S3. Both use ESP32-S3, so chip identity alone does not identify the carrier or its wiring. PlatformIO environments `n16r8` and `xiao` select the respective profiles; `n16r8` remains the default. Select the build/upload target explicitly.

Each configuration must identify its board and harness revision, GPIO mapping, bus assignments, enabled peripherals/controls, and applicable memory, USB and upload settings. Use named functions such as display chip-select and ADC clock rather than scattering board-specific pin numbers through application code. Keep peripheral settings and calibration identity explicit where the assembled hardware differs; calibration is not interchangeable merely because the controller profile changes.

Share measurement, calibration, peak tracking and display behavior across boards. Require a supported board configuration rather than silently falling back to another pin map, and expose the selected configuration in startup diagnostics. Check both builds and validate each on its matching hardware; a successful build does not verify wiring or power compatibility. M03 records XIAO bench operation; regulator current margin and exact board revision remain unverified.

## Live measurement and calibration

M02 is implementing the live gauge path in phases. Shared pressure conversion/quality/history rules,
the checked ADS1115 adapter, the live composition, and fault-aware display rendering are in place.
Physical atmospheric sensor output has been observed, and the live display and Settings zero
workflow have been implemented. Qualitative pressure/vacuum response has been observed; controlled
characterization and calibration accuracy remain open. The saved zero has survived an N16R8 power
cycle. Use the linked hardware records and M02 feature
documents to distinguish implemented software from verified sensor behavior.

- The live `n16r8` target reads the FTP sensor through the ADS1115 and RC input filter, applies the published-family conversion model, and displays signed pressure in `inH2O`. The 1.500 V family reference is used until a deliberate saved zero is available. The atmospheric observation is recorded in the [ADC component notes](../hardware/components/adc/bench-ftp-atmospheric-observation-2026-11-02.md); controlled pressure/vacuum behavior and calibration remain open.
- Track valid-sample extrema and the one-second trend independently of display refresh. The UI now suppresses current numeric pressure for unavailable, stale, I2C/ADC-error, and out-of-domain states. On-device checks confirmed live sensor display, an out-of-domain indication, a trend gap, and operation with the monitor closed; a physical I2C/ADC-fault injection remains untested.
- The source currently uses the selected nominal shared 5 V rail, +/-6.144 V PGA, 128 SPS single-shot setting, 100 kHz I2C candidate, and ADDR-ground `0x48` address. Physical bus margins, exact module identity, filter response and any additional protection remain under review. See the [ADC plan](../hardware/components/adc/README.md).

Never automatically zero while the engine runs. Zero requires the pressure port to be equalized to atmosphere. The N16R8 uses GPIO6 and the XIAO uses GPIO4 for the single multifunction button; both profiles implement the shared live-mode gesture rules recorded in the [M02 feature definition](docs/features/M02-sensor-to-display/feature.md).

W01 selects native ESP32-S3 USB for programming and diagnostics; the current N16R8 environment
enables its USB CDC serial interface and preserves GPIO19/20. UART remains a separate recovery
option, not the W01 source. Firmware runs the demo without a computer attached, and optional
diagnostics cannot wait indefinitely for host enumeration or a serial monitor.

## Multifunction button

M01 currently uses [BetterButton](lib/better-button/README.md) on the N16R8 GPIO6 input. A click
generates a normal synthetic value, a double-click generates a warning/danger value, and a long
press advances through the three demo pages. This mapping exists only to exercise M01 and does not
define final in-car controls. W01 and the L04 XIAO crosswalk document the respective carrier connections.

The retained library source is MIT-licensed and its imported revision, timing behavior, and local
adapter are documented in its [README](lib/better-button/README.md). Its 60 ms debounce, 500 ms
double-click window, and 2000 ms long-press values are library settings, not final in-car timing
requirements. Physical N16R8 testing confirmed responsive M01 gesture handling under display load.

The live and demo builds share the button adapter, but their actions differ. In the live build, a
long press cycles Gauge, Trend, Min/Max, and Settings; a click or double-click on measurement pages
does not change or synthesize pressure. Settings currently contains only `Set zero`; a double-click
opens its confirmation prompt, Cancel is selected by default, and the prompt cancels after
inactivity. The selected action is shown in a bordered card, and the active zero is shown as a
compact `DEFAULT` or `SAVED` voltage. A confirmed action asks the acquisition task to capture a
finite stable atmospheric window and save an offset; firmware cannot detect engine state or
atmospheric equalization. Keep gesture handling in the application loop so button polling and
measurement acquisition remain independent. On-device checks confirmed Cancel, the confirmation
timeout, unstable-capture rejection, and use of the saved zero after a power cycle. An actual NVS
write failure has not been induced on hardware.

### Pop the Lock on XIAO

In the `xiao` live build, hold the button to navigate from Gauge through Trend to Min/Max, then
double-click to open Pop the Lock. Tap when any part of the red-orange marker overlaps green. Each hit
adds to the streak and reverses the sweep. On a miss, the stopped marker shows the position scored
when the button went down. Tap to start a fresh round. Hold for
about 2 seconds during play or after game over to return to Gauge, then release before using the
normal gauge controls.

The firmware continues pressure acquisition, trend sampling, and extrema tracking while the game
is open. The [M04 task record](docs/features/M04-pop-the-lock/tasks.md) separates software results
from the physical XIAO display, button, and pressure-continuity checks.

## Brightness and persistent settings

Use a fixed brightness default for the initial build. Keep the requested brightness/default configurable in software where the verified display hardware supports adjustment. The numeric default, range and mechanism remain TBD. P05/Q06 have not established backlight control on this seven-pin module; a software setting alone cannot establish that capability. Do not add an unverified dimming circuit or GPIO merely to expose a setting, and do not present an unsupported brightness setting as functional.

M02 uses ESP32 Preferences/NVS for the versioned atmospheric zero record. Other user preferences,
including brightness, are outside the current feature. Keep future saved user preferences separate
from calibration records and board pin configuration; do not add a brightness control unless the
display's hardware supports it. The saved zero survived an N16R8 power cycle.

The zero record is versioned and validated before use; invalid or unavailable data falls back to
the family default. Device-side retention across restart is verified; interrupted-save recovery is
covered by host tests but has not been induced on the board. Apply the same validation and recovery
discipline to any future persisted user settings rather than mixing them into board configuration
or writing unchanged values repeatedly.

## Hardware prerequisites

Before live acquisition, document verified sensor terminals, signal voltage range, ADC input limits,
board power interfaces, grounding, and protection. W01 documents N16R8 GPIOs for the ADC's I2C and
display SPI; L04 maps the XIAO GPIOs to the same bench functions. A 5 V sensor supply does not establish compatibility
with a 3.3 V input. Resolve the affected W01 questions and verify circuit behavior before connecting
the sensor or ADC.

Use calibration of the actual sensor rather than an assumed OE transfer function. Each calibration record must define its valid pressure bounds. Firmware may report numeric pressure only within that calibrated domain; outside it, report out-of-range and direction without extrapolating or substituting an endpoint. Keep out-of-range distinct from electrical/ADC faults and from engine warning/danger classification. The advertised GM family reference points are planning evidence, not validated limits for the installed aftermarket sensor. Retain raw ADC data and reference information alongside the [calibration records](../data/README.md).

The ADS1115 and sensor share 5 V, with A0 single-ended and +/-6.144 V range selected for the assumed 0-5 V signal. The ESP32 side remains 3.3 V through an I2C translator. Remove divider compensation from this configuration; 187.5 uV/count is the nominal ADC voltage conversion at the selected range, not a pressure calibration. [W01](../hardware/wiring/bench/README.md#adc-bring-up-candidate) retains provisional address, rate and polling settings. Measure acquisition timing independently of display refresh and record the hardware/configuration with calibration.

## Implementation boundaries

Keep acquisition, calibration, filtering, peak capture, display, buttons, and persistence separable without creating a framework before it is needed. Optional serial/SD logging and Holley integration can follow the standalone gauge.

Render a shared gauge state rather than coupling sensor/calibration code to GC9A01 or its 240 x 240 resolution. The initial goal is one pressure display; multiple small displays or a larger approximately 2.1-inch module remain future options pending readability evaluation.

For each future acquisition feature, document tool versions and reproducible commands in its feature
records and the development guide. Software tests should cover calibration/sign conventions,
invalid inputs, peak preservation, and zero/reset behavior; separate bench checks must establish
electrical behavior and timing.
