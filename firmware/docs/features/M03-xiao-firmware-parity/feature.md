# Feature: XIAO Live Firmware Parity

## What is this feature?

M03 brings the existing live crankcase-pressure gauge experience to the XIAO ESP32-S3, the
controller selected for the finished gauge. It preserves the current behavior exercised on the
N16R8 bench controller while keeping the N16R8 available as a supported comparison target.

The XIAO runs the same live application: it reads the FTP sensor through the RC filter and
ADS1115, presents pressure on the GC9A01 display, responds to the multifunction button, and stores
its own atmospheric zero reference. The two controllers may require different board settings and
pin assignments, but they should not require separate copies of the gauge's measurement or
presentation behavior.

## Why it matters

The XIAO is the intended controller for the finished gauge. Porting the verified N16R8 live
experience to it checks that the project's software works on that smaller target and gives a
maintainable way to distinguish controller-specific issues from shared application issues. Keeping
the N16R8 target makes that comparison practical during later testing.

## What “done” looks like

- The live firmware builds for both the XIAO ESP32-S3 and N16R8. The N16R8 remains available for
  comparison and regression checks; M03 does not add a synthetic-demo build for the XIAO.
- The XIAO presents the same four live pages as the current N16R8 firmware: gauge, pressure trend,
  current-run minimum/maximum, and Settings.
- The existing live button behavior works on the XIAO, including page navigation and the
  user-confirmed zero workflow. The display and button remain responsive with the USB serial
  monitor open or closed.
- The XIAO acquires live pressure through the existing sensor and ADC chain. Vacuum and pressure
  produce the correct direction of change; invalid and out-of-range conditions remain visibly
  distinct from valid pressure readings.
- The gauge retains the existing pressure conversion, status bands, trend history, and current-run
  extrema behavior. M03 introduces no new pressure thresholds or calibration model.
- Zero capture starts from the documented sensor-family default on a fresh XIAO, can be accepted or
  canceled through the existing interface, and persists on that XIAO across a power cycle. A zero
  stored on the N16R8 is not copied to the XIAO.
- The XIAO and N16R8 live builds pass the project's firmware checks, and the shared host tests
  continue to pass. Existing N16R8 demo behavior remains available and unchanged.
- Physical bench verification confirms startup/display operation, button and page behavior, live
  pressure response in both directions, out-of-range indication, zero capture/cancellation, and
  persistence after reboot. Comparison results and their limits are recorded without describing
  them as certified calibration.
- Code and test documentation explain board-specific configuration and the evidence required to
  distinguish build success from physical validation.

The exact test commands, setup, and observed results belong in the approved implementation tasks;
the acceptance criteria do not assume that a source listing or successful build proves the wiring
or the physical behavior.

## What this feature is deliberately not

M03 does not add a XIAO synthetic-demo target, new gauge pages or gestures, different pressure
bands, a new pressure conversion or zero-calibration method, or a display redesign. It does not
include vehicle installation or vehicle testing.

The broader wiring audit remains separate follow-up work. M03 uses the maintained W01 wiring and
XIAO crosswalk as its design input; any necessary orientation, continuity, and rail checks must be
completed before powered bench testing. Firmware work must not silently reassign documented
connections or substitute for recording physical wiring evidence.

## Related project records

- [M03 brainstorm](brainstorm.md)
- [M02 live sensor-to-display feature](../M02-sensor-to-display/feature.md)
- [M02 implementation and verification tasks](../M02-sensor-to-display/tasks.md)
- [XIAO ESP32-S3 component guide](../../../../hardware/components/xiao-esp32s3/README.md)
- [W01 bench wiring](../../../../hardware/wiring/bench/README.md)
- [XIAO protoboard socket and GPIO crosswalk](../../../../hardware/wiring/bench/protoboard/xiao-controller-addon.md)
- [Firmware coding standards](../../coding-standards.md)
