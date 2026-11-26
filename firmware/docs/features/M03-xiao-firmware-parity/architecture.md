# Architecture: XIAO Live Firmware Parity

## Purpose and constraints

This architecture adds the XIAO ESP32-S3 as a compile-time firmware target while retaining the
N16R8 target. Both targets use the same live application, pressure logic, button interpretation,
zero-storage implementation, and display pages. Board-specific behavior is restricted to the build
profile and the small hardware configuration boundary.

M03 uses the approved [feature](feature.md) and findings in [research](research.md). W01 remains
the authority for electrical connectivity; the XIAO crosswalk supplies the selected GPIO mapping.
M03 records successful operation with that mapping and initial rail checks. Neither a successful
build nor functional operation replaces a complete pin-by-pin carrier audit or regulator margin
measurement.

## Design principles

- Keep one live application composition in `src/main.cpp`. Do not copy it into an XIAO-specific
  source tree.
- Select the controller at compile time with one PlatformIO environment and one target macro per
  board. Do not infer the board at runtime or add per-board conditionals throughout feature code.
- Keep pressure conversion, validity, sampling, status classification, trend/extrema, settings
  behavior, and NVS record semantics shared.
- Put each controller's GPIO map in a board profile and select that profile through one header that
  fails compilation if no target or multiple targets are selected.
- Keep physical peripherals behind shared adapters that receive the selected pins/configuration.
  Do not duplicate the I2C, button, or GC9A01 implementations for the XIAO.
- Treat the XIAO's Preferences/NVS as device-local storage. Preserve the same key and record format;
  a newly used XIAO starts from the family default until it captures its own zero.

## Build-time configuration

Use PlatformIO environment `n16r8` for the live N16R8 target and add `xiao` for the live XIAO
target. Both inherit the same ESP32/Arduino platform version, live source set, LVGL/LovyanGFX
dependencies, common compiler settings, and monitor settings. Each environment supplies its own
PlatformIO board ID and exactly one target macro:

| Environment | PlatformIO board ID | Compile-time target | Composition |
| --- | --- | --- | --- |
| `n16r8` | `esp32-s3-n16r8` | `LS_PCV_TARGET_N16R8` | Shared live application with N16R8 profile |
| `xiao` | `seeed_xiao_esp32s3` | `LS_PCV_TARGET_XIAO` | Same live application with XIAO profile |
| `n16r8_demo` | Inherits N16R8 | Inherits N16R8 target and adds `LS_PCV_DEMO_BUILD` | Existing sensor-free M01 synthetic demonstration; unchanged |
| `n16r8_adc` | Inherits N16R8 | Existing N16R8-only diagnostic source/profile | Existing focused ADC electrical diagnostic; unchanged in purpose |
| `native` | Native host | No embedded-board target | Existing host tests for shared hardware-independent code |

The standard XIAO profile is already defined by PlatformIO `espressif32@8.0.0`; do not add a
project-local board manifest. Keep the current platform pin. The XIAO profile supplies its own
flash/PSRAM and USB defaults; do not copy N16R8 memory settings. Confirm the resolved settings
with PlatformIO during implementation.

Use one shared PlatformIO configuration section for settings genuinely common to the two live
environments. Keep the board ID and target macro in each target environment. If PlatformIO
configuration inheritance or interpolation overrides list-valued options, make the common flags,
dependencies, and source filter explicit in the resolved configuration; do not rely on implicit
list merging. Keep the current `n16r8` default environment unless implementation evidence supports
a deliberate change.

The active-profile header is the only place that interprets the target macros:

```text
LS_PCV_TARGET_N16R8 ─┐
                     ├─> board/active_config.hpp ─> board::ActivePins
LS_PCV_TARGET_XIAO ──┘
```

That header includes the matching profile and emits a compile-time error for a missing or
conflicting target selection. Application and adapter code use the neutral `board::ActivePins`
name and do not include `board/n16r8/...` or `board/xiao/...` directly. This creates one easy-to-find
selection point and prevents a new target from silently receiving N16R8 pins.

## Board profiles and shared adapters

Use this source organization for the live application and board configuration:

```text
firmware/src/
  main.cpp                         # One application composition and runtime
  board/
    active_config.hpp              # Compile-time selection; errors on invalid selection
    n16r8/board_config.hpp          # N16R8 GPIO constants
    xiao/board_config.hpp           # XIAO GPIO constants
    common/
      arduino_wire_bus.hpp/.cpp     # Shared Arduino Wire implementation
  display/
    lvgl_gc9a01.hpp/.cpp            # One LVGL/LovyanGFX implementation and page set
  input/
    better_button_input.hpp/.cpp    # One BetterButton-to-gesture adapter
  measurement/                      # Shared ADS1115, pressure, freshness, and zero code
```

`board::ActivePins` provides compile-time values only for board-specific GPIO assignments: button,
I2C SDA/SCL, and display SCK/MOSI/DC/CS/reset. Keep the ADS1115 address, I2C rate, and transaction
timeout in one shared measurement/peripheral configuration because the selected module and W01 bus
design use the same values on both boards. The live composition creates `ArduinoWireBus` with the
selected pins and shared bus settings. The existing Wire implementation already accepts pins and
timing as constructor arguments; move it from its N16R8-only namespace/path to `board/common`
rather than cloning it for the XIAO. The separate `adc_voltage_bench_main.cpp` can use the common
adapter with the N16R8 pin profile and shared measurement settings; its diagnostic remains
N16R8-only.

The button adapter already accepts a GPIO argument. Continue constructing it from
`board::ActivePins::kButtonPin`; its event-to-gesture mapping and BetterButton timing stay shared.

Keep the GC9A01 widget/page implementation in one `LvglGc9a01` adapter. Define a small
`Gc9a01Pins` value in the display interface for SCK, MOSI, DC, CS, and reset, and pass the selected
profile's values when initializing the display. The rendering code must not read board-specific
profiles directly. Display geometry and panel behavior belong with the GC9A01 adapter, not in the
controller GPIO map. No MISO pin is used by the current write-only display setup.

## GPIO profiles

Profiles use ESP32-S3 GPIO numbers, not XIAO `D` aliases. The XIAO alias is included here to make
the relationship readable; W01 and the crosswalk remain the connection authorities.

| Function | N16R8 profile | XIAO profile |
| --- | ---: | ---: |
| Button | GPIO6 | D3 / GPIO4 |
| I2C SDA | GPIO8 | D4 / GPIO5 |
| I2C SCL | GPIO9 | D5 / GPIO6 |
| Display DC | GPIO4 | D0 / GPIO1 |
| Display reset | GPIO5 | D1 / GPIO2 |
| Display CS | GPIO10 | D9 / GPIO8 |
| Display MOSI | GPIO11 | D10 / GPIO9 |
| Display SCK | GPIO12 | D8 / GPIO7 |

The current shared peripheral configuration uses ADS1115 address `0x48`, I2C rate `100 kHz`, and
transaction timeout `10 ms`; define each once rather than repeating them in both board profiles.
Do not add a ready/alert GPIO; W01 uses polling. If the wiring audit changes an assignment, update
the crosswalk first and then update the corresponding profile and tests.

## Runtime ownership and data flow

The existing M02 task/queue ownership remains unchanged. The new board profile supplies hardware
pins; it does not change which task owns the sensor, display, or user interaction.

```mermaid
flowchart LR
    subgraph Build[Build-time selection]
        PIO[PlatformIO environment] --> Profile[Selected board profile]
    end
    Profile --> Main[Shared live application]

    Button[Button GPIO] --> Poll[BetterButton polling task]
    Poll --> GQ[Bounded gesture queue]
    GQ --> Main

    Sensor[FTP sensor] --> Filter[RC input filter]
    Filter --> ADC[ADS1115]
    ADC --> I2C[Shared Arduino Wire adapter]
    I2C --> Acquire[Shared acquisition task]
    Acquire --> MQ[Measurement snapshot mailbox]
    MQ --> Main

    Main --> UI[Shared LVGL page state]
    UI --> Display[Shared LovyanGFX / GC9A01 adapter]

    Main --> Cmd[Zero-capture command queue]
    Cmd --> Acquire
    Acquire --> NVS[This controller's Preferences/NVS]
```

- The button polling task polls at the existing short interval and sends gesture values through
  the bounded queue. It does not own the live application state or call LVGL.
- The acquisition task remains the sole owner of I2C, ADS1115 polling, pressure tracking, and
  Preferences access. It publishes snapshots after processing measurements, extrema, and trend
  slots.
- The main loop remains the sole owner of live page state and LVGL calls. USB diagnostics are
  optional, rate-limited, and nonblocking; opening or closing the monitor must not change behavior.
- A confirmed zero command travels from the application to the acquisition owner. The acquisition
  code reads/writes only the active board's own NVS; no state is transferred between controllers.

## Live behavior and composition

The XIAO live build uses the same `main.cpp` live branch as N16R8. The build does not define
`LS_PCV_DEMO_BUILD`; therefore it creates the shared ADS1115/FTP pressure source, live four-page
interface, and existing user-confirmed zero workflow. The N16R8 demo remains a separate target and
is not expanded to the XIAO. Do not add XIAO-specific pressure math, display pages, gesture rules,
status limits, or NVS formats.

The existing source code prints the N16R8-named target pins in startup diagnostics. Replace this
with generic target/profile diagnostics that report the selected board name and configured GPIOs
without requiring a separate application source or changing sensor behavior. Diagnostics must
remain best-effort and must not wait for the monitor.

## Error handling and boundaries

- If the selected target macro is missing or both target macros are set, compilation fails before
  firmware can be uploaded with an ambiguous pin map.
- If an XIAO build fails due to an effective board setting or library incompatibility, resolve it
  at the PlatformIO environment or adapter boundary. Do not fork the gauge/application source to
  conceal a configuration mismatch.
- If display or acquisition initialization fails, retain the existing visible unavailable/error
  behavior and continue servicing the other available functions. Board selection does not make a
  peripheral failure a plausible pressure reading.
- Before powered XIAO testing, verify the installed carrier orientation, relevant GPIO continuity,
  and unloaded rails according to the wiring/bring-up records. This architecture does not certify
  the XIAO carrier or close the broader wiring audit.
- Keep the displayed scale, pressure conversion, warning bands, trend cadence, extrema semantics,
  and zero capture criteria identical to the current M02 live target. M03 introduces no vehicle
  behavior or new calibration method.

## Verification design

Automated checks and physical checks establish different evidence:

| Check | What it establishes | What it does not establish |
| --- | --- | --- |
| `pio test -e native` | Shared hardware-independent logic still passes host tests. | XIAO pin selection, Arduino APIs, USB behavior, or physical wiring. |
| `pio run -e xiao` | PlatformIO resolves the XIAO board profile and compiles the shared live application. | Upload success, display operation, sensor readings, or carrier wiring. |
| `pio run -e n16r8` | Existing live comparison target remains buildable. | Physical parity by itself. |
| `pio run -e n16r8_demo` and `pio run -e n16r8_adc` | Existing N16R8 demo and diagnostic compositions remain intact if included in regression checks. | A XIAO demo or XIAO ADC diagnostic; neither is in M03 scope. |
| XIAO bench acceptance sequence | Startup/display, gestures/pages, pressure direction and comparison, out-of-range presentation, zero workflow, per-device persistence, and monitor-independent responsiveness on the physical target. | Certified pressure accuracy, validated engine alarm limits, or vehicle performance. |

Use the approved [feature acceptance criteria](feature.md) to define the manual sequence and record
results in `tasks.md`. The measured N16R8 comparison record is a practical reference, not a
calibration certificate or a basis for inventing a numeric XIAO accuracy tolerance.

## Related records

- [M03 brainstorm](brainstorm.md)
- [M03 feature](feature.md)
- [M03 research](research.md)
- [M02 measurement architecture](../M02-sensor-to-display/architecture.md)
- [XIAO component and pinout](../../../../hardware/components/xiao-esp32s3/README.md)
- [W01 bench wiring](../../../../hardware/wiring/bench/README.md)
- [XIAO carrier crosswalk](../../../../hardware/wiring/bench/protoboard/xiao-controller-addon.md)
- [Coding standards](../../coding-standards.md)

This architecture defines the design direction for M03. No firmware changes are authorized until
the remaining milestone documents are reviewed and approved.
