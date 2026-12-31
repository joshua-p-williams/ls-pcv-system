# Tasks: XIAO Live Firmware Parity

This checklist expands the approved [M03 plan](plan.md). Complete and verify one phase at a time;
reconcile discoveries with the relevant M03, firmware, and hardware records. Keep software tests,
build results, electrical observations, and on-device behavior distinct. A successful build does not
establish physical parity.

## Phase 1: Shared board profile and adapter boundary

- [x] Record the starting N16R8 regression state: run `pio test -e native` and `pio run -e n16r8`
  from `firmware/` before refactoring.
- [x] Add one compile-time active GPIO profile that selects N16R8 or XIAO and fails clearly when
  neither or both target macros are defined.
- [x] Keep each board profile limited to its GPIO mapping; keep shared ADS1115 address, I2C rate,
  and transaction timeout in one common configuration.
- [x] Replace direct N16R8 profile references in the shared live composition with the active profile.
  Keep pressure conversion, source validity, sampling, status bands, pages, gestures, and zero
  storage behavior unchanged.
- [x] Move the reusable Arduino Wire adapter out of the N16R8-specific path/namespace and construct
  it with selected SDA/SCL pins and the common bus settings.
- [x] Pass selected SPI/control pins into the shared GC9A01 adapter. Keep panel geometry and the
  LVGL pages in the display adapter; do not add a second XIAO display implementation.
- [x] Keep `adc_voltage_bench_main.cpp` and its diagnostic composition explicitly N16R8-specific.
- [x] Make startup diagnostics report the selected board/profile and its configured GPIOs using
  nonblocking, optional serial output.
- [x] Add or update host/build checks for valid and invalid target selection where practical.
- [x] Run `pio test -e native` and `pio run -e n16r8`; record commands and results.
- [x] Confirm the N16R8 live profile resolves to its existing GPIO map and that no pressure or UI
  behavior was intentionally changed.

Phase 1 verification: before refactoring, `pio test -e native` passed 38/38 and
`pio run -e n16r8` succeeded. After refactoring, `pio test -e native` again passed 38/38, and
`pio run -e n16r8`, `pio run -e n16r8_demo`, and `pio run -e n16r8_adc` all succeeded. MSYS2
UCRT64 `g++` compiled the active profile for each target macro and rejected both a missing target
macro and conflicting N16R8/XIAO macros. The profile selector and adapter boundaries compile; the
N16R8 carrier was not reflashed or physically retested in this phase, and no XIAO hardware was
powered.

## Phase 2: XIAO PlatformIO target and build regression

- [x] Add the `xiao` environment using PlatformIO's `seeed_xiao_esp32s3` board ID and the existing
  `espressif32@8.0.0` platform pin.
- [x] Share common live source selection, dependencies, and compiler settings without relying on
  list-valued environment options being merged implicitly.
- [x] Give each live target exactly one target macro and retain `n16r8` as the default environment.
- [x] Preserve `n16r8_demo`, `n16r8_adc`, and `native` for their current functions; do not add a
  XIAO synthetic-demo environment or copy N16R8 flash/PSRAM settings into the XIAO profile.
- [x] Resolve and inspect effective PlatformIO configuration for `n16r8` and `xiao`, including
  board IDs, source filters, dependencies, build flags, USB CDC settings, and upload settings.
- [x] Build `pio run -e xiao` and `pio run -e n16r8`.
- [x] Run `pio test -e native` and build `pio run -e n16r8_demo` and `pio run -e n16r8_adc` as
  regression checks.
- [x] Confirm the XIAO source composition contains the shared live application and does not include
  the synthetic demo path.
- [x] Record resolved configuration and all build/test results; investigate compiler or board
  setting differences at the target/profile boundary.

Phase 2 evidence: successful XIAO compilation verifies the toolchain and source composition only;
it does not establish USB upload, carrier wiring, or peripheral behavior.

Phase 2 verification: resolved PlatformIO configuration selects `seeed_xiao_esp32s3` for `xiao`
and `esp32-s3-n16r8` for `n16r8`, both with `espressif32@8.0.0`, Arduino, the shared live source
filter, LVGL/LovyanGFX/BetterButton dependencies, and their respective single target macros. The
XIAO target does not inherit the N16R8 flash/PSRAM profile. `n16r8` remains the default, and the
existing demo and ADC diagnostic environments remain intact. Windows PlatformIO builds succeeded
for `xiao`, `n16r8`, `n16r8_demo`, and `n16r8_adc`; `pio test -e native` passed 38/38 tests. No
firmware was uploaded and the XIAO hardware was not powered in this phase. The XIAO's 8 MB flash
size is the PlatformIO board profile setting; physical flash behavior remains for Phase 3.

## Phase 3: XIAO carrier preflight and startup

- [x] Review W01 and the current XIAO crosswalk before testing; use the maintained pin names,
  orientation, and carrier endpoints rather than inferring connections from wire colors.
- [x] With power disconnected, confirm the XIAO socket orientation and fit against the carrier
  drawing and check mapped GPIO/ground continuity and unintended shorts.
- [x] Seat the XIAO and leave removable peripherals disconnected where practical. Apply the
  documented USB bench power and measure the 3.3 V and 5 V rails at the documented points.
- [x] Record exact rail values, meter points, source mode, USB recognition, and any unexpected behavior.
  Power down before reconnecting removable modules.
- [x] Reconnect socketed modules, reapply power, and confirm rails remain plausible before
  proceeding to peripheral behavior.
- [x] Build/upload `xiao`; confirm startup and GC9A01 initialization and observe USB serial
  diagnostics with the monitor open and closed.
- [x] Confirm opening or closing the monitor does not reset the display or change responsiveness.
- [x] Stop and investigate any unexpected continuity, rail, pin-map, upload, or startup behavior
  before testing the FTP sensor path.

Phase 3 evidence: record carrier orientation, checks and measurement points, voltage observations,
upload result, startup/display state, and monitor-open/closed behavior. This is not a complete
crosswalk audit or a certification of rail capacity.

Phase 3 verification (2026-11-24): the XIAO fit and USB-C orientation matched the crosswalk. The
carrier had previously received continuity checks during soldering; the XIAO insertion and the
listed 3V3/GND/5V/VBUS positions were visually checked before power. With all removable modules
out, the 5V-to-3V3 carrier measurement settled to OL. The XIAO-only and module-loaded 3.3 V and 5 V
rails measured 3.289 V at 19/S (3V3) and 5.08 V at 21/S (5V/VBUS), relative to 20/S (GND). With
the ADC, translator and display installed, the same points measured 3.287 V and 5.07 V. The
installed translator measured 3.3 V at LV/LV1/LV2 and 4.71 V at HV/HV1/HV2 relative to GND. With
power off, ADC ADDR-to-GND continuity and ADC SDA-to-HV1 / SCL-to-HV2 continuity were confirmed.
An ADC ground connection was repaired after both controller configurations reported an I2C error;
the XIAO then operated without that error. PlatformIO uploaded `xiao` successfully on COM6 and
verified the image. Startup reported the XIAO profile with button 4, SDA/SCL 5/6 and display
SCK/MOSI/DC/CS/RST 7/9/1/8/2. The display and button operated, and opening/closing the serial
monitor did not reset or slow the display. These are initial bench voltage observations, not a
regulator current-capacity validation or a complete XIAO wiring audit.

## Phase 4: Live XIAO pages, input, and sensor path

- [x] Verify Gauge, Trend, Min/Max, and Settings pages on the XIAO display.
- [x] Verify the live button actions, including page navigation and the Settings zero workflow;
  confirm click/double-click behavior is interpreted according to the current page.
- [x] Confirm the FTP sensor, RC filter, ADS1115, and I2C path produces fresh live measurements.
- [x] Apply controlled pressure and vacuum within the documented sensor/reference limits and
  confirm the displayed value moves in the expected positive/negative directions.
- [x] Confirm valid status coloring and out-of-domain presentation are clear. Do not present
  invalid data as a current pressure value.
- [x] Confirm the Trend page shows a gap for an out-of-domain sample. Do not disturb wiring solely
  to inject a physical I2C fault.
- [x] Confirm trend history and current-run extrema advance correctly while pages are changed and
  while display rendering occurs.
- [x] Compare XIAO behavior with the S8830 in `inH2O` mode where practical. Record setup, units,
  paired readings or observed difference, and limits; do not invent an accuracy tolerance or adjust
  the conversion profile solely to force agreement.
- [x] Verify button and display responsiveness with serial monitoring both open and closed.
- [x] Record page, gesture, pressure-direction, range/fault, history, comparison, and monitor
  observations with evidence type clearly stated.

Phase 4 evidence: establish functional live behavior and practical comparison only. Do not describe
the manometer comparison as certified calibration or validated engine alarm limits.

XIAO pressure comparison (2026-11-26): manual comparison with the S8830 manometer found the
displayed pressure readings within about 0.1 inH2O of one another across the ranges checked, with
positive and negative pressure exercised. This is a reported practical bench comparison; individual
paired readings, exact endpoints, and an uncertainty analysis were not recorded. The observation
supports proceeding with the prototype conversion but does not establish calibration accuracy or
validate the engine warning/danger thresholds.

XIAO Trend check (2026-11-26): the displayed trend moved in the expected directions as positive
pressure and vacuum were applied and released. This confirms the graph responds to live samples;
the Min/Max page then showed those extremes and continued to update live. Earlier Phase 3 checks
confirmed XIAO button/display responsiveness with USB serial monitoring open and closed, without a
reset or perceptible slowdown.

Status presentation check (2026-11-26): warning/danger/normal coloring was observed during the
pressure-range check. The `OUT OF RANGE` label clipped its first and last letters on both boards.
The shared display now widens the status capsule only for that label while preserving the full text
and existing font size. Both firmware targets built with the change, and the updated display was
visually confirmed to fit. The controller target used for that visual confirmation was not recorded.
An out-of-domain reading on the XIAO Trend page displayed a gap as expected. No physical I2C/wiring
fault was injected; missing-sample behavior remains covered by the shared host tests.

Phase 4 initial observation (2026-11-24): with the sensor equalized to atmosphere and the XIAO
using `family-default`, serial logs reported `quality=valid`, raw codes 7838–7852, A0 voltage
1.469625–1.472250 V, and pressure `+1` tenth inH2O. The sample stream remained valid and stable
over the captured interval. The current provisional upper-danger boundary is 0 inH2O, so the
positive 0.1 inH2O display classification is `danger`; this is a valid measurement under the
existing threshold configuration, not a sensor/ADC transport fault or a validated engine limit.
This also records the XIAO's no-saved-zero family-default state before its Settings zero workflow is
tested. No zero was changed during this observation.

The first XIAO Settings zero-capture attempt completed quickly and displayed `ZERO NOT SAVED` with
`Reading changed during capture. Retry when steady.` A diagnostic-only `M02_ZERO_CAPTURE` line
reported a 3,750 µV window span against the 2,000 µV limit. A second atmospheric attempt spanned
6,000 µV, also exceeding that limit. The rule evaluates 64 ADC conversions (nominally about 0.5 s
at 128 samples/s); ordinary `M02_LIVE` logs do not expose every conversion. The prototype limit is
now 8,000 µV, giving 2,000 µV of margin above the larger observed atmospheric window. Host tests
accept a 6,000 µV span and reject an 8,250 µV span. On 2026-11-25, the XIAO accepted an
atmospheric capture with a 6,375 µV span (`family-default` to `saved-now`). A capture attempted
with applied positive pressure was rejected at 29,625 µV peak-to-peak while live pressure readings
were about +1.2 to +1.3 inH2O. This confirms the guard for these observed cases; the limit remains
a prototype value, not an exhaustive characterization. The serial output did not include the
exact saved mean voltage; power-cycle loading was checked later under Phase 5.

## Phase 5: XIAO zero storage and N16R8 regression

- [x] Before capturing a zero on XIAO, confirm the new device uses the documented family default
  when no XIAO zero record exists.
- [x] Confirm an existing N16R8 saved zero is not read or copied by the XIAO build.
- [x] Exercise Cancel and confirm it leaves the XIAO's stored value unchanged.
- [x] At a stable atmospheric condition and following the on-screen instructions, confirm a zero
  capture on XIAO and record its accepted source and capture-window span.
- [x] Record each device's displayed saved-zero value to the Settings screen's 1 mV precision.
- [x] Power-cycle the XIAO and confirm its saved zero is loaded and applied to live conversion.
- [x] Confirm the N16R8's stored zero remains its own value and its live target remains independent.
- [x] Re-run `pio test -e native`, `pio run -e xiao`, `pio run -e n16r8`,
  `pio run -e n16r8_demo`, and `pio run -e n16r8_adc`; record results.
- [x] Recheck N16R8 live startup and core page/input behavior where practical after the profile
  refactor.

Phase 5 evidence: record each device's zero source/value before and after reboot, Cancel behavior,
storage independence, and final regression results. Do not migrate data or change the NVS schema.

XIAO power-cycle verification (2026-11-25): after restart, the live log reported
`raw_code=7846`, `a0_uV=1471125`, `pressure=0` tenths inH2O, and `zero=saved`. This confirms the
XIAO loaded a saved zero and applied it to live conversion at that reading. The exact saved mean
voltage is not present in the supplied log. During the Cancel check, selecting the default
`CANCEL` option returned to Settings and the display continued to show `Saved 1.474 V`; this is the
UI's rounded-to-1-mV presentation of the retained XIAO setting. Independence from the N16R8 record
was confirmed by the cross-device check below.

N16R8 regression observation (2026-11-25): after uploading the shared `n16r8` live build, the
existing N16R8 setting was still shown as `Saved 1.472 V` before a new capture. The subsequent
atmospheric capture completed with `min_uV=1472250`, `max_uV=1472813`, `p2p_uV=563`, and
`limit_uV=8000`; the display returned to the gauge and later showed `Saved 1.472 V`. The XIAO's
saved display value was `1.474 V`. After the N16R8 capture, the XIAO was reinstalled and still
showed `Saved 1.474 V`. This confirms the two controllers retain separate saved zero settings in
the tested sequence. The displayed values are rounded to 1 mV.

The N16R8 shared-profile UI check began on 2026-11-25. Long presses navigated Gauge, Trend,
Min/Max, and Settings; live logs reported valid acquisition and the expected page names. Positive
and negative sensor pressure were observed on Min/Max, and Settings reported the existing saved
zero. The user later confirmed the four pages, gestures, live updates, and zero behavior operated
on both targets. This is a practical regression check, not a complete electrical crosswalk audit.

Phase 5 software regression (2026-11-25): `pio test -e native` passed 40/40 tests, and builds for
`xiao`, `n16r8`, `n16r8_demo`, and `n16r8_adc` succeeded after the capture-limit and diagnostic
changes. `git diff --check` and `python tools/check-repository.py` also passed. The 2026-11-26
closeout rerun after the shared status-capsule display adjustment again passed all 40 native tests
and all four firmware builds. N16R8 page/button behavior after the profile refactor was exercised
through the four-page cycle and live sensor response.

## Phase 6: Documentation and closeout

- [x] Update code comments and nearby firmware documentation to explain the active profile seam,
  which settings are board-specific, and how the shared adapters receive them.
- [x] Update PlatformIO/setup instructions with the XIAO build/upload workflow and note any
  verified USB differences. Keep untested instructions labeled accordingly.
- [x] Record physical bring-up and comparison evidence in the relevant XIAO/component or bench
  records; preserve measured values and limitations without treating them as calibration.
- [x] Update M03 phase results and project status to distinguish completed software, builds,
  electrical checks, and physical behavior.
- [x] Confirm the N16R8 and XIAO mappings agree with W01 and the XIAO crosswalk; do not absorb or
  imply completion of the broader wiring audit.
- [x] Run `python tools/check-repository.py` and `git diff --check`; review untracked files and
  preserve existing Git staging choices.
- [x] Summarize unmet acceptance criteria and unverified behavior before declaring M03 complete.

Phase 6 profile/documentation review: `active_config.hpp` is the single compile-time selection
point and fails if a target is missing or conflicting. N16R8 GPIO assignments remain button 6,
SDA/SCL 8/9, and display DC/RST/CS/MOSI/SCK 4/5/10/11/12, matching W01's J1 mapping. XIAO
assignments are button GPIO4, SDA/SCL GPIO5/6, and display DC/RST/CS/MOSI/SCK GPIO1/2/8/9/7,
matching P02 and L04's D3/D4/D5/D0/D1/D9/D10/D8 crosswalk. Shared ADS1115 address, I2C rate and
timeout remain in `board/common/peripheral_config.hpp`; the shared Wire and display adapters receive
the active profile pins. This confirms source/document agreement and bench operation of the selected
mapping; it does not claim every carrier trace was continuity-checked.

Phase 6 Windows verification (2026-11-26): `platformio.exe test -e native` passed 40/40 tests.
`platformio.exe run -e xiao`, `-e n16r8`, `-e n16r8_demo`, and `-e n16r8_adc` all succeeded. The
first sandboxed invocation could not access the user-level PlatformIO cache; the same checks passed
when run with access to the existing installation. `python tools/check-repository.py` and
`git diff --check` passed after documentation updates. Native Linux remains unverified.

## M03 closeout assessment

The XIAO and N16R8 live targets use the same application and pass the shared host/build regression
checks. XIAO bench checks cover all four pages, button behavior, live pressure direction, range
presentation, responsiveness with monitoring open and closed, and device-local zero persistence
after reboot. Evidence and its limits are recorded above. The N16R8 demo and ADC diagnostic
environments remain available. M03 is complete for this scope. Vehicle installation, the broader
wiring audit, calibration-grade sensor characterization, and regulator current-margin validation
remain outside M03.
