# Tasks: Pop the Lock

This checklist follows the approved [plan](plan.md) and [architecture](architecture.md). Complete
and verify the selected phase before moving to the next one. Record commands and observed results
under the corresponding phase.

## Phase 1 — Round rules and software baseline

- [x] From `firmware/`, run `pio test -e native` and `pio run -e xiao` before changing code. Record
  the host test count, build result, and any pre-existing warnings or toolchain blockers.
- [x] Add the hardware-independent round model under `src/game/`. Calculate angular position from
  a timestamp and signed angular velocity. Retain the angle at press time and resolve scoring on
  a short release. Make the timestamp and random draws controllable in host tests.
- [x] Implement hit progression, including the direction reversal, bounded speed increase, target
  width floor, and randomly chosen target center at least 90° away from the current indicator.
  Implement miss, brief flash timing, game over with final streak, and restart from initial state.
- [x] Add native cases for clockwise and counterclockwise motion, a 0° crossing, inclusive hit
  boundaries and adjacent misses, delayed delivery, reversal at the current angle, difficulty bounds,
  target placement at both offset limits, hold canceling a pending score or restart, and timestamp
  rollover. Check restart during and after the flash.
- [x] Add the round model to the native source set. Re-run `pio test -e native` and `pio run -e xiao`.
  Record the results and any differences from the software baseline.

Windows baseline on 2026-12-30: `pio test -e native` passed 40/40 and `pio run -e xiao` succeeded.
After the changes, the native suite passed 48/48, including eight round-model cases, and the XIAO
build compiled the round model and produced `firmware.bin`. The repository and whitespace checks
passed. The model uses integer millidegrees to keep fractional angles and hit boundaries exact
before display conversion.
Initial tuning is 150°/s with 12°/s added per hit up to 270°/s, a 42° target narrowed by 2° per hit
to 20°, 3° of forgiveness on each side, and a 180 ms miss flash. These are initial game settings
for the physical XIAO checks in Phase 4. The screen and live button integration are pending.

## Phase 2 — Dedicated LVGL screen

- [x] Add `src/display/pop_the_lock.h` and `.cpp` using the existing initialized display. Create
  the black screen, subtle title, center streak and subtitle, dark gray track, green target, and
  red-orange indicator. Align the arcs on the same ring and draw the moving marker as a short arc.
- [x] Own one game timer per open screen. Refresh the moving marker from elapsed time at the
  planned cadence and update the track and labels when the round state changes. Show `GAME OVER`,
  the final streak, and the temporary red track flash on a miss. Clear the flash on a restart.
- [x] Provide open, input dispatch, and close operations. Review failure cleanup when creating the
  screen or timer. Verify by inspection that successful teardown stops the timer, switches to a
  valid gauge screen before deleting the game screen, and clears game-owned handles.
- [x] Run `pio test -e native` and `pio run -e xiao`. Confirm the XIAO build compiles and links
  the game screen with the pinned libraries. Record physical screen checks in Phase 4.

The screen uses three concentric 216 px arcs with a 9 px stroke, a 33 ms timer, and the existing
240 × 240 LVGL display. The game screen supplies its own labels, and its controller restores the
caller-supplied Gauge root before deleting the game widgets. Startup cleans up when an LVGL
creation call returns failure. Allocation failures that trigger LVGL's configured assertions
retain the library's existing behavior. The live Min/Max entry and button routing are Phase 3.

Windows verification on 2026-12-30: `pio test -e native` passed 48/48 and `pio run -e xiao`
succeeded with the screen source compiled against LVGL 9.2.2. A local headless LVGL smoke check
linked the screen and round model, ran a simulated display flush, and verified wrapped arc
endpoints, hit feedback, miss flash expiry, restart, and Gauge restoration. It also verified
that 20 additional open/close cycles each returned to the initial timer count. Repository and
whitespace checks passed. Physical appearance, refresh cadence, and the hardware button remain
bench checks.

## Phase 3 — XIAO button and live application integration

- [x] Add the XIAO gameplay press, release, and one-shot hold events to the existing non-blocking
  button poll. Retain the first sampled timestamp for a qualified edge. Check bounce rejection,
  releases around the hold threshold, and the same dispatch behavior in the loop fallback.
- [x] Route a Min/Max double-click to the game on the XIAO live target. Consume launch events before
  arming gameplay, score a short press from its timestamp, and restart on a short press after a miss.
- [x] Recover from input queue loss by canceling pending scoring and re-arming after confirmed
  release. Verify delayed events from the prior screen cannot score, restart, or change gauge pages.
- [x] Handle game exit from a hold. Restore Gauge from the latest retained snapshot, stop the game
  timer, and complete the input handoff after release so the next press is available for normal
  gauge navigation. Exercise edge timing, cancellation, queue loss, and re-arming with deterministic
  checks where practical.
- [x] Keep the live measurement mailbox and LVGL service running during play. Defer gauge widget
  rendering while the game is active. Trace the normal and waiting-for-first-measurement paths so both
  return to a usable Gauge page. Check that game input cannot issue a zero-capture command.
- [x] Run `pio test -e native`, `pio run -e xiao`, `pio run -e n16r8`, `pio run -e n16r8_demo`,
  and `pio run -e n16r8_adc`. Record the results and verify the game entry is scoped to the
  XIAO live target.

The XIAO game begins with a Min/Max double-click. It uses provisional 20 ms stable-edge debounce
and a 2000 ms hold threshold. The initial stable sample's timestamp is carried with each qualified
edge. BetterButton still supplies the normal gauge gestures. The poller resets its legacy gesture
state at the game exit release, and the same dispatcher is used in the loop fallback. On queue
overflow, pending game input is discarded and the poller resumes delivery after a qualified release.

Windows host verification on 2026-12-30: `pio test -e native` passed 55/55. Seven new tests cover
candidate bounce, release near the hold threshold, one-shot holds, timer rollover, stale launch
input, exit release consumption, and handoff after input loss. PlatformIO built `xiao`, `n16r8`,
`n16r8_demo`, and `n16r8_adc` successfully with no compiler warnings reported. The matrix ran as
`pio run -j 8 -e xiao -e n16r8 -e n16r8_demo -e n16r8_adc`. ELF symbol inspection confirmed the
game screen entry and input routing are linked only into `xiao`. The repository and whitespace
checks passed. The full task/queue path, frame cadence, and measurements collected during gameplay
still need the live XIAO bench checks.

## Phase 4 — Physical XIAO bench verification

Phase 4 is closed for functional XIAO bench use. The closeout uses the operator observations and
software checks below.

- [x] Identify the XIAO, upload the firmware, and observe live gauge diagnostics after startup.
  See the [bench crosswalk](../../../../hardware/wiring/bench/protoboard/xiao-controller-addon.md)
  and [upload procedure](../../development-environment.md) for setup.
- [x] Exercise game entry, scoring, direction reversal, speed progression, and game-over feedback
  on the round display. Assess sweep motion visually and retest after the redraw correction.
- [x] Verify wraparound and overlap scoring, flash, and restart in software. Record the operator's
  general gameplay result after the overlapping-arc scoring update.
- [x] Confirm hold-to-exit returns to Gauge in an operator bench check.
- [x] Confirm live pressure collection continues during play and Trend and Min/Max retain data
  afterward.
- [x] Confirm that the Settings zero prompt opens and an atmospheric-zero reset can be performed.

### Bench evidence limits

- The operator assessed display motion visually. Track clearance, text readability, hits at
  individual positions around 0°, and the fastest sweep were not recorded as separate checks.
- The exact restart state and restart during the flash were checked in software. Bench notes
  do not distinguish exits during play from exits after game over, or record the release,
  next gauge gesture, and repeated-cycle scenarios individually.
- The operator reported continued pressure tracking and retention. A controlled input in `inH2O`,
  paired Gauge and reference readings, and the resulting trend and extremum were not logged.
- The Settings zero reset was reported. A separate cancel check was not recorded.

XIAO bench session on 2026-12-30. After the USB connection was established, `pio device list` showed
COM5. A read-only flash identification check reported an ESP32-S3 with 8 MB flash. The command
`pio run -e xiao -t upload --upload-port COM5` succeeded, verified the written images, and reset the
board. A 12-second serial capture after upload returned 43 valid live pressure diagnostics at
0.0 inH2O. The sampled page transitioned from Trend to Min/Max, history filled from 21 to 30 slots,
and the firmware reported the saved zero reference. Two subsequent serial windows yielded another
349 valid diagnostics at 0.0 inH2O. The diagnostic page field showed Min/Max throughout those
windows. It identifies the underlying gauge page and cannot confirm that the game was visible.
The serial windows did not capture a controlled pressure change.

Operator observation on 2026-12-30. The game displayed the streak, registered hits in the green
target, reversed and sped up after hits, and showed `GAME OVER` on a miss. On-panel motion looked
smooth at zero and even streaks, and jittery at odd streaks. Cadence was assessed visually.

A headless LVGL 9.2.2 check reproduced the asymmetry with a simulated 45 ms update and no serial
connection. The 6° marker moved farther than its width in this check. LVGL's combined arc setter
updates the end first, so on a counterclockwise step it briefly sees an almost full arc and
invalidates most of the widget. Advancing the leading endpoint first in each direction reduced the
counterclockwise flush from 48,841 pixels to 722. The clockwise flush stayed at 684 pixels. These
are simulated flush areas. The operator reported that the reverse sweep smoothed out after the
corrected build was uploaded.

The operator also reported that some misses left the marker visibly in the green. The round
judged the press angle but originally froze the marker at the later angle when release processing
finished. Miss feedback now freezes at the scored press angle. A native regression covers a tap
that begins outside the target but is released with the marker centered inside it. The new build
was uploaded and verified on COM5. The native suite passed 56/56, the headless LVGL check passed
again, and all four firmware environments built successfully.

The operator confirmed hold-to-exit and reported misses when only part of the marker overlapped the
target. The overlap test now includes both half-widths, approximately 5° for the two rounded caps,
and the existing 3° forgiveness margin. Native cases exercise the two boundaries and rounded-cap
contact across 0°. The native suite passed 57/57, all four firmware builds and the headless LVGL
check passed, and the overlap-scoring build was uploaded and verified on COM5. The operator reported
that the updated game was working well on the display. No individual edge positions or frame timing
measurements were recorded.

The operator confirmed that pressure collection continued during play and that Trend and Min/Max
retained their values afterward. The operator also reported that the Settings zero prompt allowed
a reset and worked as expected. The observations establish functional behavior. The applied pressure,
test setup, paired readings, and Settings cancel behavior were not reported for this check.

## Wrap-up

- [x] Run the final Phase 3 build and host-test matrix. Record host, build, and physical results
  independently in the phase records. Reconcile any implementation deviations in the M04 documents.
- [x] Document the implemented controls in the [firmware README](../../../README.md) and update
  [project status](../../../../docs/status.md) with the software results and open bench checks.
- [x] From the repository root, run `python tools/check-repository.py`, `git diff --check`, and
  `git diff --cached --check`. Review any new untracked files and record the validation results.

Windows closeout rerun on 2026-12-30 passed 55/55 native tests and all four PlatformIO builds
(`xiao`, `n16r8`, `n16r8_demo`, and `n16r8_adc`). The bench results are recorded above.
