# Plan: Pop the Lock

Build the timing rules first so the scoring boundaries can be checked with a controlled clock and
random source. Then build the LVGL screen, connect the XIAO button and gauge navigation, and verify
the integrated game on the live bench setup.
[Feature](feature.md), [Research](research.md), [Architecture](architecture.md)

## Implementation sequence

1. **Establish the software baseline and implement the round rules.** Run the existing Windows
   host suite and build the XIAO target. Add the hardware-independent model for elapsed-time
   sweep, timestamped press scoring, difficulty, target placement, and miss and restart states.
   Use fixed timestamps and random draws in tests to cover a target crossing 0°, forgiveness
   boundaries, late event delivery, direction reversal, speed and width bounds, the 90° target
   separation, game-over restart, and `millis()` rollover.

   **Exit evidence.** The host suite passes with the new cases, and the XIAO build compiles the
   game rules alongside the existing gauge application. Record the baseline and phase results.

2. **Implement the dedicated LVGL screen.** Build the track, target, indicator, and labels. Add
   the screen's open and close operations, timer-driven rendering, miss flash, and restart view.
   Use the existing display and LVGL servicing. Check that the timer and screen have clear
   ownership on both successful and failed creation paths, and that teardown occurs after the
   Gauge screen is active. Verify the UI physically once the real entry and exit paths are wired.

   **Exit evidence.** The XIAO build compiles and links the game screen with the pinned libraries,
   and host tests still pass. Inspect the screen creation and cleanup paths against the approved
   architecture.

3. **Connect the XIAO button and live application.** Add timestamped gameplay events to the
   existing polling path. Integrate Min/Max double-click, short-press scoring and restart,
   hold-to-exit, and release back to normal Gauge navigation. Keep consuming measurement snapshots
   during play and force a fresh Gauge render on exit. Cover debounce, delayed events, queue loss,
   and release re-arming with deterministic checks where possible. Build the XIAO and the retained
   N16R8 targets to check that the game entry is scoped to the XIAO live build.

   **Exit evidence.** Host tests and all listed firmware builds pass. The normal XIAO application
   build includes game entry, play, exit, and a return to ordinary Gauge input. Physical gesture
   feel and measurement continuity are verified in Phase 4.

4. **Verify on the XIAO bench and record the result.** Use the known live XIAO/GC9A01/button and
   ADS1115 bench configuration. Identify the connected board before uploading the XIAO image.
   Check readability on the round display, cadence and the 0° crossing, hit and miss behavior,
   reversal and the difficulty ramp, flash and restart, and hold-to-exit both while playing and
   after game over. Repeat entry and exit and confirm that the release after exit leaves the
   Gauge page active. During play, apply a controlled change to the pressure input long enough
   to leave a trend sample and large enough to establish a new run extremum. Exit and check the
   live reading, trend, and Min/Max against that change. Exercise the ordinary pages and the
   Settings zero confirmation and cancel path. Record tuning values, the method used to assess
   cadence, and any limits on the evidence. Update the firmware usage guide and project status
   to reflect the implementation and actual verification.

   **Exit evidence.** The task record states the observed results for each bench scenario,
   separately from host and build results. The final build matrix and repository checks pass.
   Any unavailable bench evidence remains open in the task record and milestone status.

## Verification commands

Run the appropriate software checks from `firmware/` for each phase. Use the full matrix after
application integration and at closeout.

```text
pio test -e native
pio run -e xiao
pio run -e n16r8
pio run -e n16r8_demo
pio run -e n16r8_adc
```

For the physical check, identify the XIAO with `pio device list` and upload with
`pio run -e xiao -t upload --upload-port <xiao-port>`. Use the existing USB monitor procedure when
collecting diagnostics. Validate the documents from the repository root with
`python tools/check-repository.py`, `git diff --check`, and `git diff --cached --check`. Review new
untracked files separately.
[Firmware setup and upload](../../development-environment.md),
[XIAO bench crosswalk](../../../../hardware/wiring/bench/protoboard/xiao-controller-addon.md)

## Risks to verify

- Synchronous SPI rendering can delay visual feedback. Check cadence on the physical display and
  compare button-down timing with the visible indicator, especially at the fastest speed. Record
  whether cadence was measured or assessed visually before drawing a frame-rate conclusion.
- A long press spans several rounds of polling and can leave a release or delayed gauge gesture
  in flight. Verify a hold from each game state, then a gauge press immediately after releasing.
- Pressure acquisition can continue even if the loop stops consuming current snapshots. A pressure
  change during play that appears in the later trend and extrema verifies more than a fresh value
  displayed immediately after exit. Use the existing bench pressure range and keep the evidence
  specific to the game and acquisition continuity.
