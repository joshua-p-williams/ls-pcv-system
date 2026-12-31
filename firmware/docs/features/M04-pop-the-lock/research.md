# Research: Pop the Lock

The [approved feature](feature.md) uses the existing XIAO ESP32-S3, GC9A01 display, and button.
This research checks the installed library sources and the current firmware paths against the
feature requirements. Physical game behavior remains a bench verification item.

## Display widgets and timing

- The XIAO PlatformIO environment pins LVGL 9.2.2 and LovyanGFX 1.2.35. The installed packages
  report those same versions. The current configuration enables Montserrat sizes 10, 14, 20,
  and 32. The pinned LVGL defaults enable both the arc and line widgets with this configuration.
  [PlatformIO configuration](../../../platformio.ini), [LVGL configuration](../../../include/lv_conf.h),
  [LVGL 9.2.2 defaults](https://github.com/lvgl/lvgl/blob/v9.2.2/src/lv_conf_internal.h)
- LVGL measures arc angles clockwise from 3 o'clock. `lv_arc_set_bg_angles` controls the track
  arc and `lv_arc_set_angles` controls the foreground segment directly. A `0°` to `360°` arc can
  draw a full track. A short segment can cross 0° with a numerically higher start than end. The
  pinned implementation invalidates affected arc regions for endpoint changes and invalidates
  the whole widget for a rotation change. Using a short arc for the moving indicator is therefore
  a candidate for local redraws. A headless regression reproduced a larger counterclockwise
  redraw when the end moves past the old start. Advancing the leading endpoint first kept redraws
  small in both directions. Physical frame cadence still needs bench verification.
  [LVGL arc documentation](https://lvgl.io/docs/open/9.2/widgets/arc),
  [LVGL 9.2.2 arc implementation](https://github.com/lvgl/lvgl/blob/v9.2.2/src/widgets/arc/lv_arc.c),
  [M04 verification record](tasks.md#phase-4--physical-xiao-bench-verification)
- The adapter already provides `millis()` as LVGL's tick source and calls `lv_timer_handler()`
  from the Arduino loop. The pinned timer interface provides `lv_timer_create`, `lv_timer_pause`,
  `lv_timer_resume`, and `lv_timer_delete`. Timer callbacks run during the handler, so elapsed time
  is the basis for sweep position when callbacks run late. The existing loop is the context for
  screen and timer calls. LVGL allows loading a separate root screen and deleting it after a
  different screen is active.
  [Display adapter](../../../src/display/lvgl_gc9a01.cpp),
  [LVGL timers](https://lvgl.io/docs/open/9.2/overview/timer),
  [LVGL threading](https://lvgl.io/docs/open/9.2/porting/os),
  [LVGL displays and screens](https://lvgl.io/docs/open/9.2/overview/display)
- The display refresh timer defaults to 33 ms, roughly 30 refresh opportunities per second.
  The separate 100 ms interval in `main.cpp` governs ordinary gauge updates. The GC9A01 adapter
  uses partial RGB565 rendering and transfers dirty rectangles synchronously at a configured
  20 MHz SPI clock. A full 240 × 240 RGB565 pixel transfer alone would take about 46 ms at that
  clock, before drawing and transaction overhead. This calculated figure favors small redraws
  during play. It provides no measured frame rate.
  [LVGL refresh default](https://github.com/lvgl/lvgl/blob/v9.2.2/src/lv_conf_internal.h),
  [Display adapter](../../../src/display/lvgl_gc9a01.cpp), [Application loop](../../../src/main.cpp)

## Button input and pressure tracking

- The XIAO profile maps the active-low button to D3/GPIO4. The polling task samples the button
  once per FreeRTOS tick and queues gesture enums. The loop consumes those enums. The current
  live gesture handler ignores a double-click on Min/Max, leaving that entry available. On
  Settings, double-click is already part of the atmospheric-zero workflow.
  [XIAO board profile](../../../src/board/xiao/board_config.hpp),
  [XIAO wiring crosswalk](../../../../hardware/wiring/bench/protoboard/xiao-controller-addon.md),
  [Application gesture routing](../../../src/main.cpp)
- BetterButton uses a 60 ms debounce interval, a 500 ms multi-click window measured from the
  accepted press, and a 2000 ms long-press threshold. Its application adapter reports the final
  gesture without an edge timestamp. For a hypothetical sweep of 180°/s, 60 ms corresponds to
  10.8° and 500 ms to 90°. The game therefore needs a timestamp from button-down, qualified by
  debounce, plus release or hold information. When the loop receives the event, its processing
  time can differ from the time the player pressed. A hold must consume its corresponding release
  before ordinary gauge input resumes.
  [BetterButton timing constants](../../../lib/better-button/src/BetterButton.h),
  [BetterButton implementation](../../../lib/better-button/src/BetterButton.cpp),
  [Input adapter](../../../src/input/better_button_input.cpp)
- The ADS1115 task updates trend history and extrema within the pressure source before publishing
  a snapshot to the one-slot mailbox. Older display snapshots may be replaced while the underlying
  tracking continues. The loop still needs to consume snapshots during play. The ordinary gauge
  renderer selects and loads a gauge page on each render when a different screen is active, so
  leaving that render path running unchanged would replace the game screen.
  [ADS1115 pressure source](../../../src/measurement/ads1115_pressure_source.cpp),
  [Application loop](../../../src/main.cpp), [Display adapter](../../../src/display/lvgl_gc9a01.cpp)

## Circular scoring and target placement

The shortest distance between two angles is the smaller of the two paths around the circle. For
example, `358°` is `4°` from `2°`. Comparing this distance to the target half-width plus forgiveness
gives the same scoring rule on either side of 0°. Sampling a clockwise offset in the inclusive
range `90°` through `270°` from the current indicator position guarantees the required minimum
distance to the next target center. The installed Arduino core exposes `random(min, max)` with an
exclusive upper bound and normally uses `esp_random()` as its source. The game's placement needs
ordinary pseudorandom variation, which the existing platform can supply.
[Espressif random number documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/random.html)

## Items for bench verification

- Measure drawing cadence on the XIAO with the live sensor connected and check for a clean sweep
  through 0°. Confirm that the visible indicator and scoring agree when rendering runs late.
- Tune initial speed, speed progression, target widths, forgiveness, and flash duration to the
  physical screen and button. Check a short tap, a hold through the exit threshold, and release
  after exit. Verify that misses stop the sweep and a restart clears the flash.
- Exercise repeat entry and exit with live readings. Check that pressure changes during the game
  appear in the trend and can update run extrema. The earlier XIAO bench results establish the
  gauge baseline. The game’s performance and measurement continuity still need their own results.
  [M03 bench task record](../M03-xiao-firmware-parity/tasks.md)
