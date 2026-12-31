# Plan: XIAO Live Firmware Parity

This is the fourth planning document for [M03](feature.md), following its approved
[research](research.md) and [architecture](architecture.md). It orders the implementation and
verification work. The phase checklist belongs in `tasks.md`, which will be drafted after this plan
is reviewed and approved. No firmware changes are authorized by this plan.

## Approach

First isolate board-specific GPIO assignments behind the compile-time profile boundary while
keeping the currently working N16R8 live application intact. Then add the XIAO PlatformIO target
and verify both target configurations and existing regression targets. Only after the XIAO build
is sound should it be installed on the carrier and powered. Physical checks proceed from connector
orientation and unpowered continuity to unloaded power, firmware startup, and finally the complete
sensor-to-display path. Finish by checking per-device zero persistence and re-running N16R8
regression checks.

Keep implementation changes limited to board selection and the adapters that currently depend on
N16R8 names. Pressure conversion, status bands, sampling and history behavior, page rendering,
button gestures, zero workflow, and storage format remain shared and unchanged. Record host tests,
builds, electrical observations, and on-device behavior as separate kinds of evidence. Follow W01
and the XIAO crosswalk for wiring; this milestone does not absorb the broader crosswalk audit.

## Sequence

1. **Capture the N16R8 regression baseline and introduce the shared profile seam.** Review the live
   composition, display pin setup, Wire adapter, and existing target environments. Add one
   compile-time active GPIO profile for N16R8 and XIAO, with a clear compile failure if selection is
   missing or conflicting. Move the reusable Arduino Wire adapter out of the N16R8-named location
   and namespace. Pass display GPIOs into the shared GC9A01 adapter while keeping panel geometry
   and LVGL pages in that adapter. Keep the ADC-only diagnostic explicitly N16R8-specific. Update
   N16R8 startup diagnostics to describe the selected profile without changing live behavior.

   **Exit evidence:** the native host tests and `pio run -e n16r8` pass. The N16R8 live target still
   selects its existing GPIO mapping, uses the same shared adapters, and retains its current M02
   behavior. Invalid target selection is rejected at compile time. No XIAO hardware is powered in
   this phase.

2. **Add and resolve the XIAO PlatformIO environment.** Add `xiao` using the official
   `seeed_xiao_esp32s3` profile from the pinned `espressif32@8.0.0` platform. Share common
   dependencies, compiler options, and source selection without relying on accidental list merging.
   Keep the existing N16R8 environment as the default and retain `n16r8_demo`, `n16r8_adc`, and
   `native` for their current purposes. Resolve target macros, USB CDC settings, and upload behavior
   from the effective environment rather than copying N16R8-specific memory or upload settings.

   **Exit evidence:** `pio project config` or equivalent PlatformIO output shows the intended board,
   source set, dependencies, and target macro for both live targets. `pio run -e xiao`,
   `pio run -e n16r8`, and the applicable existing regression builds pass; `pio test -e native`
   passes. The XIAO target does not include the demo source or define the demo build macro. A
   successful compile establishes build compatibility only, not physical operation.

3. **Preflight and start the XIAO on the bench.** Confirm the controller socket and orientation
   against the maintained carrier drawing and crosswalk. With power disconnected, check mapped GPIO
   paths and grounds for continuity and check for unintended shorts. Seat the XIAO, leave removable
   peripherals disconnected where practical, and apply the documented USB bench power. Measure the
   3.3 V and 5 V carrier rails at documented points before connecting removable modules; then
   reconnect them with power off and recheck that the rails remain plausible. Upload the XIAO build
   and confirm USB recognition, startup, display initialization, and optional diagnostics with the
   monitor open and closed.

   **Exit evidence:** record orientation and continuity observations, measured unloaded and
   connected rail values with measurement points, upload/monitor result, and whether the four-page
   live interface starts.
   Stop and resolve any unexpected short, rail, pin-map, or USB behavior before testing the sensor
   path. These checks establish the observed carrier state; they do not close the broader wiring
   audit or certify electrical margins.

4. **Verify live interface and sensor-to-display behavior on XIAO.** Exercise all four existing
   pages and the live button interactions. Confirm the FTP/RC/ADS1115 path produces fresh readings,
   the pressure and vacuum directions are correct, status colors and out-of-domain indication are
   consistent with the N16R8 behavior, and trend/extrema continue to update. Compare pressure
   movement with the S8830 manometer using the same documented units and setup where practical.
   Keep observations qualitative unless paired measurements support a stated comparison. Confirm
   display and button responsiveness with USB serial monitoring both open and closed.

   **Exit evidence:** record each page and gesture check, sensor direction, any observed range/fault
   presentation, serial-monitor behavior, and paired manometer observations with limitations. Do
   not change the pressure conversion, thresholds, or warning bands merely to make the XIAO match a
   particular observation; investigate a discrepancy at the profile, wiring, supply, or shared
   adapter boundary first. A manual comparison is not a calibration certificate.

5. **Verify XIAO zero workflow, device-local persistence, and N16R8 regression.** On a fresh XIAO,
   confirm the family default is used independently of any N16R8 record. Exercise cancel and
   confirmed zero capture using the existing instructions and a stable atmospheric condition.
   Confirm the captured value is stored in the XIAO's own Preferences/NVS and is applied after a
   power cycle. Then rebuild and, where practical, recheck the N16R8 live behavior to ensure the
   profile refactor did not regress the supported comparison target.

   **Exit evidence:** record initial XIAO zero source, cancel behavior, accepted capture result,
   persisted value/source after reboot, and evidence that N16R8 storage remains independent. Run
   native tests and all relevant firmware builds again. Do not copy or migrate the N16R8's saved zero
   to the XIAO; no new storage format or calibration method is introduced.

6. **Reconcile documentation and closeout evidence.** Update M03 tasks with actual commands and
   outcomes. Update board configuration documentation, firmware setup instructions, and project
   status only where the implemented target or measured evidence changes them. Preserve the
   distinction between design mapping, successful compilation, measured bench behavior, and
   physical parity. Record remaining unverified behavior rather than inferring completion from
   builds.

   **Exit evidence:** repository checks and `git diff --check` pass; links and configuration names
   match the implementation. The M03 completion summary separately states automated, build,
   electrical, and on-device results and lists any incomplete acceptance criteria.

## Verification and definition of done

M03 is complete when the same live application builds and operates on XIAO and N16R8, all shared
host tests and relevant build targets pass, and the XIAO physical bench checks demonstrate the
approved four-page live behavior, pressure response, button interaction, monitor-independent
responsiveness, and XIAO-local zero persistence through reboot. Existing N16R8 demo and ADC
diagnostic targets remain available for their existing purposes. The larger wiring audit and
vehicle installation/testing remain outside this milestone.

Keep evidence classes separate:

- **Automated:** native tests for shared hardware-independent behavior and target-selection guards.
- **Build:** effective PlatformIO configuration and builds for XIAO, N16R8, and applicable
  regression environments.
- **Electrical bench:** observed carrier orientation, continuity, and unloaded rail measurements.
- **On-device behavior:** upload/startup, pages, gestures, sensor response, status/fault display,
  monitor-open/closed operation, and zero persistence.
- **Pressure comparison:** paired readings or observations with the instrument setup and limits
  stated; not a certified calibration.

## Risks and constraints

- The XIAO crosswalk is the project assignment record, but physical fit and carrier pin continuity
  still need to be checked before applying power. A successful compile cannot detect reversed
  headers or wiring.
- PlatformIO environment inheritance may replace list-valued options. Inspect the resolved
  configuration so source filters, dependencies, and flags are correct for each environment.
- XIAO USB CDC, upload-port selection, and reset behavior may differ from N16R8. Preserve
  nonblocking diagnostics and verify without assuming identical USB behavior.
- Preferences/NVS is physically separate on each controller. Tests must demonstrate per-device
  behavior rather than imply a shared store.
- Differences in physical readings should first be investigated as supply, wiring, selected GPIO,
  adapter, or component behavior. M03 does not authorize new pressure calibration or thresholds.
- The S8830 comparison is useful for direction and approximate scale, with previously reported
  differences of about 0.1–0.3 inH2O during a manual sweep. It does not establish absolute
  accuracy or a mandatory XIAO pass/fail tolerance.
- Native Linux verification remains pending; M03 does not make it a prerequisite for this XIAO
  bring-up unless a platform-specific issue requires it.

See [architecture](architecture.md) for module boundaries and the [feature](feature.md) for the
approved behavior and acceptance criteria. Exact commands and checkboxes will be recorded in
`tasks.md` after this plan is approved.
