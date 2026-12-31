# M03 — XIAO Firmware Parity Brainstorm

This note records the initial scope discussion for M03. It is a brainstorm, not an approved feature
specification, architecture, implementation plan, or authorization to change firmware.

## Desired outcome

Bring the existing live gauge firmware to the XIAO ESP32-S3 so it provides the same user-visible
experience and functionality already exercised on the N16R8 bench controller. Retain both boards
as supported targets so differences can be isolated to board configuration or hardware rather than
duplicated application behavior.

## Agreed direction

- M03 is the next firmware milestone and targets XIAO parity with the current N16R8 live build.
- Keep the N16R8 build environment as a supported target and add a separate XIAO environment.
- Select the target at compile time through PlatformIO configuration. Do not add runtime board
  autodetection.
- M03 covers the live firmware target only. Do not add a synthetic XIAO demo environment; the
  existing N16R8 demo remains a separate development aid.
- Share the gauge application, measurement logic, display behavior, and settings workflow. Keep
  board-specific pin assignments and required USB/build settings in the board configuration.
- Zero-reference data is stored in each controller's own non-volatile storage. The XIAO starts with
  the documented sensor-family default until a zero is captured on that device; it does not inherit
  an offset saved by the N16R8.
- End-to-end physical bench verification is part of M03 completion, not merely an optional follow-up
  after a successful compile.

## Expected parity

The XIAO target should preserve the current live N16R8 behavior:

- GC9A01 gauge, trend, min/max, and Settings pages;
- multifunction-button navigation and zero-capture confirmation/cancellation;
- live pressure acquisition through the FTP sensor, RC input filter, and ADS1115;
- the current pressure conversion, status presentation, out-of-range handling, and history behavior;
- per-device zero capture, NVS persistence, and restoration after reboot; and
- responsive display and button operation whether or not the USB serial monitor is open.

Only board-specific setup, such as GPIO assignments and USB/serial configuration, is expected to
differ. M03 does not add new gauge behavior or change the existing pressure bands, conversion, or
settings semantics.

## Proposed verification approach

The milestone should include these bench checks, performed after the XIAO is installed in the
documented carrier orientation and the relevant wiring/power checks are complete:

1. Build the XIAO target and rerun the N16R8 build and shared host tests.
2. Upload to the XIAO and verify reliable startup and the gauge display.
3. Verify page navigation and button response with the serial monitor open, then closed.
4. Use the existing syringe/manometer setup to apply controlled vacuum and pressure. Check sign,
   display response, approximate agreement with the manometer, and out-of-range indication.
5. Exercise zero capture: cancel once, capture with the sensor open to atmosphere and stable, then
   verify near-zero display and persistence after a power cycle.
6. Confirm the N16R8 target still builds and its existing behavior remains available for comparison.

This bench sequence demonstrates practical functional parity; it does not establish a laboratory
calibration or validate engine operating limits. Record build/test results separately from physical
measurements and wiring checks.

## Research topics for the review documents

- The PlatformIO board identifier, framework/platform settings, and memory/USB options for the
  specific XIAO ESP32-S3 target.
- Whether existing display, button, and ADS1115 libraries work unchanged with the XIAO environment
  and selected board package.
- The authoritative XIAO GPIO mapping from the maintained bench wiring and crosswalk documents,
  including pins reserved or affected by USB, boot, flash, or board peripherals.
- How to represent board-specific pin and USB settings cleanly while retaining one shared
  application and avoiding scattered preprocessor branches.
- Build, upload, host-test, and physical acceptance commands and the evidence to record for each.
- The remaining physical wiring/crosswalk checks needed before powering the XIAO on the carrier.

The wiring audit remains separate follow-up work. M03 should use the maintained wiring/crosswalk
as its design input and identify any physical prerequisite that must be checked before applying
power; it should not silently change the documented net assignments.

## Boundaries

M03 is a live controller-support and parity milestone. It does not include a XIAO synthetic-demo
target, vehicle installation, new features, a display redesign, new engine thresholds, or a new
sensor calibration method. A passing build alone is insufficient for completion; the agreed XIAO
bench checks must also pass.
