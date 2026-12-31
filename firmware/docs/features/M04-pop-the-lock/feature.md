# Feature: Pop the Lock

## What is this feature?

M04 adds a hidden, single-button timing game to the live gauge on the Seeed Studio XIAO ESP32-S3.
The player double-clicks on the Min/Max page to open the game, taps as a moving indicator crosses
the target, and tries to build a streak. Holding the button for about 2 seconds returns to the main
Gauge page from either play or the game-over screen.

## Why it matters

The 240 × 240 round GC9A01 display and the existing button are enough for an optional game. Giving
the game its own screen lets the gauge continue recording crankcase pressure, updating the trend,
and capturing run extrema while the player uses the display.

## What done looks like

- A double-click on the XIAO's Min/Max page opens a fresh game with a streak of zero. The press
  sequence that launched the game is consumed before gameplay accepts another input.
- The LVGL screen shows a black background, a dark gray circular track near the display perimeter,
  a bright green target arc on that track, and a red-orange indicator. A large white streak count
  sits in the center, with a small subtitle below it and a subdued title above it.
- An LVGL timer advances the indicator using elapsed time and targets 30–60 visual updates per
  second. The indicator sweeps continuously at a constant speed between hits and passes smoothly
  through 0°.
- A short press is judged against the indicator at button-down, with the result applied when the
  button is released. A hit occurs when any part of the red marker overlaps the green target,
  with a small extra margin and correct behavior at 0°. A hold exits without registering a hit,
  miss, or restart.
- Each hit adds one to the streak, reverses the sweep, increases its speed slightly during the
  difficulty ramp, and narrows the target until it reaches a minimum width. The first target is
  randomly positioned. On subsequent hits, the new target center is randomly chosen at a shortest
  angular distance of at least 90° from the indicator when the target is placed.
- A miss stops the sweep, flashes the track red briefly, and shows **GAME OVER** with the final
  streak. The next short press starts a fresh round at the initial speed, direction, target width,
  and streak of zero.
- The game owns its screen, timing, and round state in a dedicated module. The live gauge can open
  and close the game repeatedly without stale timers, extra input events, or a screen transition
  that interrupts sampling. The exit gesture is consumed before the Gauge page accepts input.
- Pressure acquisition, trend history, and extrema tracking continue during play, through a miss,
  and after exit. Returning to the gauge shows current pressure and retains readings collected
  during play. The normal page navigation and atmospheric-zero workflow still work.
- The XIAO live build and existing firmware regression checks pass. Bench verification on the XIAO
  exercises display readability, rotation, hit and miss behavior, restart, hold-to-exit, repeat
  entry, and measurement continuity. The bench record distinguishes those observations from build
  and host-test results.

## Scope

The XIAO live build is the gameplay target. The game uses the existing GC9A01 display and button
connections. The streak is session-only.

## Related project records

- [M03 XIAO live firmware parity](../M03-xiao-firmware-parity/feature.md)
- [Firmware button behavior and setup](../../../README.md)
- [XIAO ESP32-S3 component guide](../../../../hardware/components/xiao-esp32s3/README.md)
- [GC9A01 display component guide](../../../../hardware/components/gc9a01-display/README.md)
