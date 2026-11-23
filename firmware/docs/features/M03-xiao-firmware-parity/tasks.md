# Tasks: XIAO Live Firmware Parity

This checklist expands the approved [M03 plan](plan.md). Complete and verify one phase at a time;
reconcile discoveries with the relevant M03, firmware, and hardware records. Keep software tests,
build results, electrical observations, and on-device behavior distinct. A successful build does not
establish physical parity.

## Phase 1: Shared board profile and adapter boundary

- [ ] Record the starting N16R8 regression state: run `pio test -e native` and `pio run -e n16r8`
  from `firmware/` before refactoring.
- [ ] Add one compile-time active GPIO profile that selects N16R8 or XIAO and fails clearly when
  neither or both target macros are defined.
- [ ] Keep each board profile limited to its GPIO mapping; keep shared ADS1115 address, I2C rate,
  and transaction timeout in one common configuration.
- [ ] Replace direct N16R8 profile references in the shared live composition with the active profile.
  Keep pressure conversion, source validity, sampling, status bands, pages, gestures, and zero
  storage behavior unchanged.
- [ ] Move the reusable Arduino Wire adapter out of the N16R8-specific path/namespace and construct
  it with selected SDA/SCL pins and the common bus settings.
- [ ] Pass selected SPI/control pins into the shared GC9A01 adapter. Keep panel geometry and the
  LVGL pages in the display adapter; do not add a second XIAO display implementation.
- [ ] Keep `adc_voltage_bench_main.cpp` and its diagnostic composition explicitly N16R8-specific.
- [ ] Make startup diagnostics report the selected board/profile and its configured GPIOs using
  nonblocking, optional serial output.
- [ ] Add or update host/build checks for valid and invalid target selection where practical.
- [ ] Run `pio test -e native` and `pio run -e n16r8`; record commands and results.
- [ ] Confirm the N16R8 live profile resolves to its existing GPIO map and that no pressure or UI
  behavior was intentionally changed.

Phase 1 evidence: record host test totals, build result, changed profile/adapter boundaries, and any
changes needed to preserve N16R8 behavior. Do not test XIAO hardware in this phase.

## Phase 2: XIAO PlatformIO target and build regression

- [ ] Add the `xiao` environment using PlatformIO's `seeed_xiao_esp32s3` board ID and the existing
  `espressif32@8.0.0` platform pin.
- [ ] Share common live source selection, dependencies, and compiler settings without relying on
  list-valued environment options being merged implicitly.
- [ ] Give each live target exactly one target macro and retain `n16r8` as the default environment.
- [ ] Preserve `n16r8_demo`, `n16r8_adc`, and `native` for their current functions; do not add a
  XIAO synthetic-demo environment or copy N16R8 flash/PSRAM settings into the XIAO profile.
- [ ] Resolve and inspect effective PlatformIO configuration for `n16r8` and `xiao`, including
  board IDs, source filters, dependencies, build flags, USB CDC settings, and upload settings.
- [ ] Build `pio run -e xiao` and `pio run -e n16r8`.
- [ ] Run `pio test -e native` and build `pio run -e n16r8_demo` and `pio run -e n16r8_adc` as
  regression checks.
- [ ] Confirm the XIAO source composition contains the shared live application and does not include
  the synthetic demo path.
- [ ] Record resolved configuration and all build/test results; investigate compiler or board
  setting differences at the target/profile boundary.

Phase 2 evidence: successful XIAO compilation verifies the toolchain and source composition only;
it does not establish USB upload, carrier wiring, or peripheral behavior.

## Phase 3: XIAO carrier preflight and startup

- [ ] Review W01 and the current XIAO crosswalk before testing; use the maintained pin names,
  orientation, and carrier endpoints rather than inferring connections from wire colors.
- [ ] With power disconnected, confirm the XIAO socket orientation and fit against the carrier
  drawing and check mapped GPIO/ground continuity and unintended shorts.
- [ ] Seat the XIAO and leave removable peripherals disconnected where practical. Apply the
  documented USB bench power and measure the 3.3 V and 5 V rails at the documented points.
- [ ] Record rail values, meter points, source mode, USB recognition, and any unexpected behavior.
  Power down before reconnecting removable modules.
- [ ] Reconnect socketed modules, reapply power, and confirm rails remain plausible before
  proceeding to peripheral behavior.
- [ ] Build/upload `xiao`; confirm startup and GC9A01 initialization and observe USB serial
  diagnostics with the monitor open and closed.
- [ ] Confirm opening or closing the monitor does not reset the display or change responsiveness.
- [ ] Stop and investigate any unexpected continuity, rail, pin-map, upload, or startup behavior
  before testing the FTP sensor path.

Phase 3 evidence: record carrier orientation, checks and measurement points, voltage observations,
upload result, startup/display state, and monitor-open/closed behavior. This is not a complete
crosswalk audit or a certification of rail capacity.

## Phase 4: Live XIAO pages, input, and sensor path

- [ ] Verify Gauge, Trend, Min/Max, and Settings pages on the XIAO display.
- [ ] Verify the live button actions, including page navigation and the Settings zero workflow;
  confirm click/double-click behavior is interpreted according to the current page.
- [ ] Confirm the FTP sensor, RC filter, ADS1115, and I2C path produces fresh live measurements.
- [ ] Apply controlled pressure and vacuum within the documented sensor/reference limits and
  confirm the displayed value moves in the expected positive/negative directions.
- [ ] Confirm valid status coloring, out-of-domain presentation, and trend gaps are consistent with
  the existing live behavior. Do not present invalid data as a current pressure value.
- [ ] Confirm trend history and current-run extrema advance correctly while pages are changed and
  while display rendering occurs.
- [ ] Compare XIAO behavior with the S8830 in `inH2O` mode where practical. Record setup, units,
  paired readings or observed difference, and limits; do not invent an accuracy tolerance or adjust
  the conversion profile solely to force agreement.
- [ ] Verify button and display responsiveness with serial monitoring both open and closed.
- [ ] Record page, gesture, pressure-direction, range/fault, history, comparison, and monitor
  observations with evidence type clearly stated.

Phase 4 evidence: establish functional live behavior and practical comparison only. Do not describe
the manometer comparison as certified calibration or validated engine alarm limits.

## Phase 5: XIAO zero storage and N16R8 regression

- [ ] Before capturing a zero on XIAO, confirm the new device uses the documented family default
  when no XIAO zero record exists.
- [ ] Confirm an existing N16R8 saved zero is not read or copied by the XIAO build.
- [ ] Exercise Cancel and confirm it leaves the XIAO's stored value unchanged.
- [ ] At a stable atmospheric condition and following the on-screen instructions, confirm a zero
  capture on XIAO and record its accepted value/source.
- [ ] Power-cycle the XIAO and confirm its saved zero is loaded and applied to live conversion.
- [ ] Confirm the N16R8's stored zero remains its own value and its live target remains independent.
- [ ] Re-run `pio test -e native`, `pio run -e xiao`, `pio run -e n16r8`,
  `pio run -e n16r8_demo`, and `pio run -e n16r8_adc`; record results.
- [ ] Recheck N16R8 live startup and core page/input behavior where practical after the profile
  refactor.

Phase 5 evidence: record each device's zero source/value before and after reboot, Cancel behavior,
storage independence, and final regression results. Do not migrate data or change the NVS schema.

## Phase 6: Documentation and closeout

- [ ] Update code comments and nearby firmware documentation to explain the active profile seam,
  which settings are board-specific, and how the shared adapters receive them.
- [ ] Update PlatformIO/setup instructions with the XIAO build/upload workflow and note any
  verified USB differences. Keep untested instructions labeled accordingly.
- [ ] Record physical bring-up and comparison evidence in the relevant XIAO/component or bench
  records; preserve measured values and limitations without treating them as calibration.
- [ ] Update M03 phase results and project status to distinguish completed software, builds,
  electrical checks, and physical behavior.
- [ ] Confirm the N16R8 and XIAO mappings agree with W01 and the XIAO crosswalk; do not absorb or
  imply completion of the broader wiring audit.
- [ ] Run `python tools/check-repository.py` and `git diff --check`; review untracked files and
  preserve existing Git staging choices.
- [ ] Summarize unmet acceptance criteria and unverified behavior before declaring M03 complete.

## M03 closeout criteria

M03 is ready to close only when the XIAO and N16R8 live targets use the same application and pass
the shared host/build regression checks; the XIAO physical bench checks cover all four pages,
button behavior, live pressure direction, range presentation, responsiveness with monitoring open
and closed, and XIAO-local zero persistence after reboot; and the evidence is recorded in the
repository with its limits. Retain the existing N16R8 demo and ADC diagnostic environments. Vehicle
installation and the broader wiring audit remain outside M03.
