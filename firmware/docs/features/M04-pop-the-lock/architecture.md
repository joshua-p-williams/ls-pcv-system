# Architecture: Pop the Lock

The XIAO live application opens Pop the Lock as an LVGL screen on the existing GC9A01 display.
The screen owns its widgets and timer, and the game rules use timestamped button events. The
Arduino loop continues consuming measurement snapshots while the acquisition task continues
polling the ADS1115 and updating trend history and extrema.
[Feature specification](feature.md), [Research](research.md)

## Module boundaries

| Location | Responsibility |
| --- | --- |
| `src/main.cpp` | Own the active UI mode, route the existing button events, open and close the game, and resume Gauge rendering from the latest measurement. |
| `src/input/better_button_input.hpp` and `.cpp` | Keep BetterButton gauge gestures and expose timestamped gameplay events from the existing polling context on the XIAO. The input adapter depends on the selected GPIO and has no LVGL calls. |
| `src/display/pop_the_lock.h` and `.cpp` | Create, show, and release the LVGL screen. Own the game timer, translate game state into widgets, and return an exit request to the application when a hold is received. |
| `src/game/pop_the_lock_round.hpp` and `.cpp` | Compute sweep position, validate hits, advance difficulty, choose target centers from supplied random draws, and maintain waiting-for-release, flash, and game-over state. Accept explicit millisecond timestamps and an injected random source for deterministic host checks. |

Enable the game composition only in the XIAO live profile. The screen and round code accept
configuration and events without reading board macros, panel pins, or pressure data. The N16R8
live, demo, and ADC builds use their existing entry points. Keep the RGB565 buffer and the SPI
display driver in `LvglGc9a01`. The game uses the already initialized LVGL display.
[Application composition](../../../src/main.cpp), [PlatformIO environments](../../../platformio.ini),
[Display adapter](../../../src/display/lvgl_gc9a01.hpp)

## Input and screen handoff

1. **Gauge mode.** Use the existing BetterButton gestures for the measurement pages and Settings.
   The XIAO live handler opens the game only on a Min/Max double-click after display initialization.
   The application changes mode only when the game has a screen and timer ready to start. If setup
   fails, release any partially created game objects and keep normal Min/Max navigation available.
2. **Gameplay input.** Observe the active-low GPIO alongside the existing BetterButton poll in the
   same input adapter. On the XIAO, qualify press and release candidates with a stable debounce
   interval while retaining the time each qualified edge was first sampled. A candidate that
   reverses before qualification is discarded. Publish press, release, and one hold event per
   press through the XIAO's bounded input queue. Compute the hold from the press timestamp at
   about 2000 ms. A possible release seen before that threshold must resolve through debounce
   before the poller reports a hold. The polling task owns GPIO and debounce state. The loop
   owns gesture routing, scoring and LVGL. If the polling task fails to start, the existing
   loop fallback runs the same adapter and dispatcher.
3. **During play.** Use gameplay events and ignore gauge gesture results. Arm scoring only on a
   fresh qualified press after entry. The end of the launch double-click may still be in the event
   stream, so a release alone cannot score. Evaluate the angle for the accepted press timestamp
   and store the pending result. Resolve it once on a short release. A hold cancels that pending
   result, including a pending restart on the game-over screen.
4. **Exit.** Stop the game timer, restore the main Gauge screen from the latest retained snapshot,
   then delete the game screen and clear its handles. Use an immediate screen load for this handoff
   so the Gauge is active before deletion. Force the render even if the cached gauge page, quality,
   and display interval would otherwise allow it to be skipped. Keep the button sequence owned by
   the game through the qualified release. Reset or re-arm the BetterButton recognizer in the input
   polling context at the released boundary so it cannot emit a delayed gameplay gesture or group
   one with the first gauge press. Apply the same sequence from active play, during a miss flash,
   and on the game-over screen.

Queue sends are non-blocking. If the XIAO gameplay event stream overflows, signal the loss, discard
pending scoring input, and require a fresh qualified press after a confirmed released state. A
missing transition must never be interpreted as a hit, restart, or hold. Route by event order and
millisecond timestamp at mode boundaries so delayed input from the previous screen cannot act on
the new one. Use unsigned elapsed-time arithmetic for debounce, holds, and animation across
`millis()` rollover.
[Input adapter](../../../src/input/better_button_input.cpp),
[BetterButton implementation](../../../lib/better-button/src/BetterButton.cpp)

## Round and rendering model

- Use one clockwise angle convention for the geometry and game logic, with `0°` at 3 o'clock.
  Calculate sweep angle from a reference angle, reference time, and signed angular velocity.
  The timer renders that angle at the current time. The same calculation can evaluate an earlier
  button event delivered after an SPI transfer. Handle wraparound in both directions and retain
  fractional angle until converting coordinates for display.
- Compare the press angle to the target center by shortest circular distance. The hit threshold
  sums the target and marker half-widths, the reach of both rounded caps, and a small forgiveness
  margin. The drawing and round model share the ring geometry. On a hit, evaluate the current sweep
  position when applying the result, then use it as the reference so the indicator stays in place through the
  reversal, and change the velocity and target. Select the first target over a full circle and
  later targets using a clockwise offset of `90°` through `270°` from the current angle. Narrow
  the target to a positive minimum and bound the speed ramp so the narrowest target remains
  playable. Speed, width, margin, and flash duration are game tuning values to verify on the XIAO.
- Draw the track and target with `lv_arc`, and use a separate short red-orange arc for the moving
  marker. Give the arcs the same center and align them to the same track radius. Keep the arc
  controls visually hidden and non-interactive. Use the bundled Montserrat fonts for the title,
  streak and subtitle. Redraw the moving segment via angle endpoints while keeping the track and
  labels static until their content changes. Start with about a 33 ms game-timer period to match the
  existing display refresh cadence.
- On a miss, freeze the marker at the scored press angle, show `GAME OVER` and the final streak,
  and use a timer deadline to clear the red track flash. This shows which position was judged
  when the marker has moved between press and release. A short press after a miss starts a
  fresh round, including during the flash. The timer is owned by the open screen, so repeat entry
  creates one fresh timer and game-over timing cannot carry over to another screen.
[LVGL and display timing evidence](research.md#display-widgets-and-timing)

## Measurement and verification boundaries

During play the loop keeps servicing LVGL, consuming measurement snapshots, updating their
freshness, and running the current diagnostic path. It skips ordinary gauge widget renders that
would replace the active screen. The acquisition task continues handling ADS1115 results, trend
slots and peaks. Return to Gauge with current validity and pressure, then present the retained
measurements when the user navigates to Trend or Min/Max. Game actions do not issue zero-capture
commands or reset the measurement tracker.

Host verification can supply timestamps and random draws to exercise wraparound, delayed delivery,
release and hold, the speed and width bounds, target spacing, and restart. Build checks cover the
normal XIAO target and the existing firmware environments. XIAO bench verification covers the
rendered arc at 0°, frame cadence, press timing, mode handoffs, and live trend and peak capture
during repeated play. The design uses the existing board profile and harness.
[ADS1115 pressure source](../../../src/measurement/ads1115_pressure_source.cpp),
[XIAO wiring crosswalk](../../../../hardware/wiring/bench/protoboard/xiao-controller-addon.md)
