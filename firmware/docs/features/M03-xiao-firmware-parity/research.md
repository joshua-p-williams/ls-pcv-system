# Research: XIAO Live Firmware Parity

## Purpose and scope

This document records the existing firmware boundaries and the published support for building
the standard XIAO ESP32-S3 with the project's current PlatformIO platform. It informs the M03
[feature](feature.md), especially the requirement to maintain one shared application for the XIAO
and N16R8. It does not select final source organization or authorize implementation; those belong
in the architecture and later review documents.

Research was checked against repository sources and official PlatformIO, Espressif, and Seeed
references on 2026-11-13. The purchased XIAO's physical board revision and carrier wiring have not
been verified by this firmware research.

## Prior art reviewed

- The current `firmware/platformio.ini`, live `firmware/src/main.cpp`, N16R8 board profile and
  Arduino Wire adapter, display adapter, button adapter, and M02 measurement/zero-storage code.
- The M03 approved [brainstorm](brainstorm.md) and [feature](feature.md), the M02
  [architecture](../M02-sensor-to-display/architecture.md), and the
  [firmware coding standards](../../coding-standards.md).
- The XIAO [component guide](../../../../hardware/components/xiao-esp32s3/README.md),
  [P02 pinout](../../../../hardware/pinouts/xiao-esp32s3.md), and the proposed
  [XIAO carrier crosswalk](../../../../hardware/wiring/bench/protoboard/xiao-controller-addon.md).
- PlatformIO's official XIAO board page and the `v8.0.0` board manifest, Espressif's Arduino USB
  CDC documentation, and PlatformIO's environment inheritance documentation.

## Firmware boundaries found before Phase 1

The following table records the implementation reviewed during M03 research, before Phase 1's
profile refactor. The final column reconciles those findings with the implemented Phase 1 boundary;
the baseline observations remain useful for understanding why the refactor was needed.

| Existing area | Pre-Phase 1 evidence | M03 Phase 1 result |
| --- | --- | --- |
| Gauge and measurement rules | The private `gauge-core` library and `src/measurement/` hold pressure conversion, sampling, status, history, and zero-capture behavior. Native tests compile the measurement core without Arduino hardware. | These components and their tests remain shared; Phase 1 did not fork measurement behavior by board. |
| Live application composition | `src/main.cpp` directly selected `board/n16r8/board_config.hpp` and the N16R8-namespaced Wire adapter. | `board/active_config.hpp` now selects `board::ActivePins` from one target macro. The shared composition uses those pins and shared peripheral constants. |
| Button adapter | `BetterButtonInput` accepts a GPIO number in its constructor and translates BetterButton events to the shared gesture enum. | The adapter remains shared and receives the active profile's button GPIO. |
| I2C adapter | `ArduinoWireBus` already accepted `TwoWire`, SDA/SCL GPIOs, clock, and timeout, but lived under `board/n16r8` and in the N16R8 namespace. | It now lives under `board/common`, in the common board namespace. Board profiles supply GPIOs; `peripheral_config.hpp` owns the shared ADS1115 address, bus rate, and timeout. |
| Display adapter | `display/lvgl_gc9a01.cpp` contained the shared LVGL pages and LovyanGFX panel setup, but imported N16R8 constants directly for SPI pins and display dimensions. | The shared display adapter receives a `Gc9a01Pins` value. The 240 by 240 panel geometry and page rendering remain in the display layer. |
| Zero storage | `PreferencesZeroStore` uses the ESP32 Arduino Preferences API; no N16R8 GPIO is involved. | It remains shared. Each board's flash/NVS is separate, so the XIAO has its own zero record. |
| PlatformIO targets | `n16r8` is the live build, `n16r8_demo` is the synthetic comparison, `n16r8_adc` is a focused electrical diagnostic, and `native` runs host tests. | Phase 1 adds the N16R8 target macro to the live environment and keeps the diagnostic tied directly to N16R8. Phase 2 will add only the live XIAO target; no XIAO synthetic target is planned. |

Before Phase 1, `main.cpp` and `lvgl_gc9a01.cpp` contained direct N16R8 references outside the
board profile. Phase 1 moved live composition to one compile-time profile seam and removed the
display and shared acquisition adapters' dependency on the N16R8 profile. The remaining N16R8
references belong to the target selector, its GPIO map, and the intentionally N16R8-only ADC
diagnostic. Application, pressure, page, and gesture behavior remain board-neutral without
per-board conditionals scattered through `gauge-core`, measurement logic, or LVGL page code.

## PlatformIO and board support

The project currently pins `espressif32@8.0.0` and uses Arduino for its ESP32-S3 firmware. PlatformIO
provides the standard Seeed board ID `seeed_xiao_esp32s3`; the official board manifest exists in
the exact `v8.0.0` platform tag. This means the currently selected platform release has a native
board profile for the purchased standard XIAO. A project-local replacement board manifest or a
separate platform package is not indicated by the available evidence.

The `v8.0.0` manifest sets the XIAO's ESP32-S3 target, 8 MB flash partition, `qio_opi` memory type,
PSRAM support flag, and USB-related Arduino flags. The current PlatformIO board page reports 8 MB
flash and the ESP32-S3 target. This agrees with the selected standard-board documentation; it does
not identify the revision of any received board. The N16R8 and XIAO have different flash layouts,
so each PlatformIO board profile must remain active for its own environment rather than copying
N16R8 flash/PSRAM settings into the XIAO configuration.

PlatformIO supports shared configuration for build environments. Its `extends` feature can inherit
environment settings, but it replaces rather than merges repeated list-valued settings in some
cases. In particular, library dependencies, build flags, and source filters must be checked in the
resolved environment instead of assuming two lists will combine. A common `[env]` section or
deliberately shared options can reduce duplication while each target retains its own board and
board-specific values.

## Board mapping and peripheral compatibility

The XIAO crosswalk maps these functions. M03 adopted this mapping in the firmware profile and
exercised the assembled XIAO carrier; the table remains a design map, not a complete continuity
record for every carrier connection:

| Function | XIAO header alias | ESP32-S3 GPIO | Evidence/source |
| --- | --- | ---: | --- |
| Display data/command | D0 | GPIO1 | P02 and XIAO crosswalk |
| Display reset | D1 | GPIO2 | P02 and XIAO crosswalk |
| Multifunction button | D3 | GPIO4 | P02 and XIAO crosswalk |
| I2C SDA | D4 | GPIO5 | P02, W01 and XIAO crosswalk |
| I2C SCL | D5 | GPIO6 | P02, W01 and XIAO crosswalk |
| Display chip select | D9 | GPIO8 | P02 and XIAO crosswalk; used as a GPIO output rather than display MISO |
| Display MOSI | D10 | GPIO9 | P02 and XIAO crosswalk |
| Display clock | D8 | GPIO7 | P02 and XIAO crosswalk |

The Seeed pinout names these pins by board aliases and GPIO numbers. Firmware GPIO APIs require the
GPIO number; the alias (for example, D4) is not interchangeable with its GPIO number. W01 and the
crosswalk remain the assignment authority. M03 bench operation confirms the selected profile
works for the tested carrier configuration; the broader pin-by-pin wiring audit remains separate.

The N16R8 already runs the same ESP32-S3 family, Arduino core, LVGL 9.2.2, and LovyanGFX 1.2.35.
The project uses SPI for the GC9A01 and an explicit-pin Arduino `Wire` bus for the ADS1115. The
selected XIAO profile is also ESP32-S3/Arduino, and the adapters accept configurable pins. No
published incompatibility was found that requires a separate display or measurement codebase.
At the time of this research, successful XIAO compilation and physical operation were pending.
Implementation and bench results are recorded in the M03 task file; shared SoC family alone does
not prove identical board wiring or behavior.

## USB diagnostics and device-local storage

The PlatformIO XIAO manifest in the pinned platform tag defines `ARDUINO_USB_MODE=1` and
`ARDUINO_USB_CDC_ON_BOOT=1`. Espressif documents USB CDC as the ESP32-S3 serial interface that can
be used for flashing and serial-monitor diagnostics. The current live firmware uses `Serial` for
optional diagnostics and sets its transmit timeout to zero so an unopened host monitor cannot hold
up normal work. The XIAO target should preserve those nonblocking semantics. The effective macros,
upload-port behavior, reset behavior, and monitor-open/closed operation must be confirmed in the
resolved build and on the physical board; do not copy N16R8-specific upload assumptions without
testing.

M02 stores the zero reference through ESP32 Preferences/NVS. NVS belongs to each controller's own
flash; it is not shared between boards. A fresh XIAO therefore uses the documented family default
until a zero is explicitly captured on the XIAO. No import or migration of the N16R8's saved zero is
needed or expected.

## Maintainability recommendation

Research supports one application codebase with build-time board selection. The key maintainability
problem is not the shared pressure logic; it is that board pin constants are currently named and
referenced specifically as N16R8 throughout the embedded composition and display-panel setup.
The architecture should centralize selection of a board profile, keep each board's GPIO/power/USB
facts in its own profile, and pass the selected configuration into shared adapters. Common
measurement logic, LVGL pages, button interpretation, Preferences storage, and task ownership should
remain shared. Any target-specific branches should be limited to the composition/adapter boundary,
not spread through feature behavior.

This is a direction for the architecture review, not a final file/class design. Keep refactoring
limited to the N16R8-specific coupling required to add XIAO support; do not restructure unrelated
firmware or hardware documentation as part of M03.

## Open questions for architecture and planning

- What is the smallest clear compile-time configuration seam that lets `main.cpp` and the display
  panel obtain one selected board's pins without including board-named profiles throughout shared
  code?
- Should `ArduinoWireBus` move from the N16R8-named directory/namespace into common ESP32 Arduino
  support, given that its constructor already receives all board-specific settings?
- Should the display adapter receive its panel GPIOs through a configuration object, or should a
  thin board-selected panel binding provide them while the LVGL pages stay shared?
- Which PlatformIO settings belong in a common section, and how will resolved `lib_deps`,
  `build_flags`, and source filters be checked for both environments?
- What exact USB CDC and upload settings does the resolved XIAO environment require to support
  flashing and optional serial diagnostics without blocking operation?
- Which routine orientation, continuity, and rail checks must be recorded before applying power to
  the XIAO carrier? The broader crosswalk audit remains separate follow-up work.

No additional product preference is needed to proceed. These are implementation-boundary and
verification details for the architecture, plan, and tasks. The XIAO build, upload, display, sensor
comparison, and saved-zero behavior remain unverified until performed.

## References

| Reference | Research use |
| --- | --- |
| [PlatformIO Seeed Studio XIAO ESP32S3 board documentation](https://docs.platformio.org/en/latest/boards/espressif32/seeed_xiao_esp32s3.html) | Official board ID, MCU, reported flash, upload method, and supported frameworks. |
| [PlatformIO `seeed_xiao_esp32s3.json` at platform tag `v8.0.0`](https://raw.githubusercontent.com/platformio/platform-espressif32/v8.0.0/boards/seeed_xiao_esp32s3.json) | Exact pinned-platform defaults: 8 MB partition, memory type, PSRAM flag, USB flags, frequency, and upload settings. |
| [PlatformIO Espressif 32 `v8.0.0` release](https://github.com/platformio/platform-espressif32/releases/tag/v8.0.0) | Confirms the platform release and supported Arduino framework package for the current project pin. |
| [PlatformIO environment `extends` documentation](https://docs.platformio.org/en/stable/projectconf/sections/env/options/advanced/extends.html) | Configuration inheritance behavior and the warning that values are not necessarily merged. |
| [PlatformIO `build_src_filter` documentation](https://docs.platformio.org/en/stable/projectconf/sections/env/options/build/build_src_filter.html) | How environment source filters select and exclude sources. |
| [Espressif Arduino USB CDC documentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/usb_cdc.html) | CDC serial interface and transmit-timeout API. |
| [Seeed XIAO ESP32-S3 front pinout](https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/img/XIAO_ESP32-S3_front_pinout.png) | Manufacturer header aliases and GPIO numbering, cross-referenced with P02 and the project crosswalk. |
| [Project XIAO P02 interface](../../../../hardware/pinouts/xiao-esp32s3.md) and [L04 XIAO crosswalk](../../../../hardware/wiring/bench/protoboard/xiao-controller-addon.md) | Project-assigned signals, GPIOs, carrier endpoints, and evidence limits. |

The official PlatformIO docs and versioned manifest establish that the selected board profile is
available; they do not establish a successful local build, physical pin alignment, regulator margin,
or hardware operation. Those remain separate M03 verification evidence.
