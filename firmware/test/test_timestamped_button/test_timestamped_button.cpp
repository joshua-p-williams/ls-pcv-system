#include <unity.h>

#include <cstdint>
#include <limits>

#include "input/timestamped_button.hpp"

using ls_pcv::input::ButtonEdge;
using ls_pcv::input::GameButtonHandoff;
using ls_pcv::input::TimestampedButton;
using ls_pcv::input::TimestampedButtonEvent;

namespace {

constexpr std::uint32_t kDebounceMs = 20;
constexpr std::uint32_t kHoldMs = 2000;

/// Report both the selected edge and the original millisecond timestamp on failure.
void assertEvent(ButtonEdge expectedEdge, std::uint32_t expectedAtMs, TimestampedButtonEvent event) {
  TEST_ASSERT_EQUAL_INT(static_cast<int>(expectedEdge), static_cast<int>(event.edge));
  if (expectedEdge != ButtonEdge::kNone) TEST_ASSERT_EQUAL_UINT32(expectedAtMs, event.atMs);
}

/// Each edge uses the last uninterrupted candidate after switch bounce.
void debounce_keeps_the_first_stable_sample_and_rejects_bounce() {
  TimestampedButton button(kDebounceMs, kHoldMs);
  assertEvent(ButtonEdge::kNone, 0, button.sample(true, 100));
  TEST_ASSERT_FALSE(button.isReleased());
  assertEvent(ButtonEdge::kNone, 0, button.sample(false, 108));
  TEST_ASSERT_TRUE(button.isReleased());
  assertEvent(ButtonEdge::kNone, 0, button.sample(true, 115));
  assertEvent(ButtonEdge::kNone, 0, button.sample(true, 134));
  assertEvent(ButtonEdge::kPress, 115, button.sample(true, 135));
  assertEvent(ButtonEdge::kNone, 0, button.sample(false, 152));
  assertEvent(ButtonEdge::kNone, 0, button.sample(true, 160));
  assertEvent(ButtonEdge::kNone, 0, button.sample(false, 165));
  assertEvent(ButtonEdge::kRelease, 165, button.sample(false, 185));
  TEST_ASSERT_TRUE(button.isReleased());
}

/// A release that begins before the threshold stays a short press through debounce.
void release_candidate_before_hold_threshold_can_qualify_later() {
  TimestampedButton button(kDebounceMs, kHoldMs);
  button.sample(true, 100);
  assertEvent(ButtonEdge::kPress, 100, button.sample(true, 120));
  assertEvent(ButtonEdge::kNone, 0, button.sample(false, 2099));
  assertEvent(ButtonEdge::kNone, 0, button.sample(false, 2100));
  assertEvent(ButtonEdge::kRelease, 2099, button.sample(false, 2119));
}

/// A held switch produces one hold before release even if polling skipped the deadline.
void late_release_cannot_replace_or_repeat_the_hold() {
  TimestampedButton button(kDebounceMs, kHoldMs);
  button.sample(true, 100);
  assertEvent(ButtonEdge::kPress, 100, button.sample(true, 120));
  assertEvent(ButtonEdge::kHold, 2100, button.sample(false, 2108));
  assertEvent(ButtonEdge::kNone, 0, button.sample(false, 2127));
  assertEvent(ButtonEdge::kRelease, 2108, button.sample(false, 2128));

  button.sample(true, 3000);
  assertEvent(ButtonEdge::kPress, 3000, button.sample(true, 3020));
  assertEvent(ButtonEdge::kNone, 0, button.sample(false, 4995));
  assertEvent(ButtonEdge::kHold, 5000, button.sample(true, 5001));
  assertEvent(ButtonEdge::kNone, 0, button.sample(true, 5200));
}

/// Debounce and hold intervals use unsigned subtraction through timestamp rollover.
void edge_timing_crosses_millis_rollover() {
  TimestampedButton button(kDebounceMs, kHoldMs);
  const std::uint32_t pressedAtMs = std::numeric_limits<std::uint32_t>::max() - 10;
  assertEvent(ButtonEdge::kNone, 0, button.sample(true, pressedAtMs));
  assertEvent(ButtonEdge::kPress, pressedAtMs, button.sample(true, pressedAtMs + kDebounceMs));
  assertEvent(ButtonEdge::kHold, pressedAtMs + kHoldMs, button.sample(true, pressedAtMs + kHoldMs));
}

/// A queued launch edge, bare release, or inherited hold cannot play the first round.
void game_waits_for_a_press_from_its_own_screen() {
  GameButtonHandoff handoff;
  TEST_ASSERT_TRUE(handoff.allowsGaugeGestures());
  handoff.start(1000);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEdge::kNone),
                        static_cast<int>(handoff.route({ButtonEdge::kPress, 999})));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEdge::kNone),
                        static_cast<int>(handoff.route({ButtonEdge::kRelease, 1020})));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEdge::kNone),
                        static_cast<int>(handoff.route({ButtonEdge::kHold, 1050})));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEdge::kPress),
                        static_cast<int>(handoff.route({ButtonEdge::kPress, 1100})));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEdge::kRelease),
                        static_cast<int>(handoff.route({ButtonEdge::kRelease, 1150})));
  TEST_ASSERT_TRUE(handoff.isPlaying());
}

/// Exit holds leave Gauge input blocked until the corresponding release has been consumed.
void exit_hold_consumes_its_release_before_gauge_navigation() {
  GameButtonHandoff handoff;
  handoff.start(100);
  handoff.route({ButtonEdge::kPress, 125});
  TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEdge::kHold),
                        static_cast<int>(handoff.route({ButtonEdge::kHold, 2125})));
  TEST_ASSERT_FALSE(handoff.isPlaying());
  TEST_ASSERT_FALSE(handoff.allowsGaugeGestures());
  TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEdge::kNone),
                        static_cast<int>(handoff.route({ButtonEdge::kRelease, 2150})));
  TEST_ASSERT_TRUE(handoff.allowsGaugeGestures());
}

/// Lost events invalidate a pending tap and allow recovery of a missed exit release.
void stream_loss_needs_a_fresh_press_or_confirmed_exit_release() {
  GameButtonHandoff handoff;
  handoff.start(100);
  handoff.route({ButtonEdge::kPress, 150});
  handoff.discardPending();
  handoff.resynchronize();
  TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEdge::kNone),
                        static_cast<int>(handoff.route({ButtonEdge::kRelease, 200})));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEdge::kPress),
                        static_cast<int>(handoff.route({ButtonEdge::kPress, 250})));
  handoff.route({ButtonEdge::kHold, 2250});
  handoff.discardPending();
  TEST_ASSERT_FALSE(handoff.allowsGaugeGestures());
  handoff.resynchronize();
  TEST_ASSERT_TRUE(handoff.allowsGaugeGestures());
}

}  // namespace

/// Unity tests have no shared fixture to create.
void setUp() {}

/// Unity tests have no shared fixture to tear down.
void tearDown() {}

/// Run the independent input-timing and mode-handoff checks.
int main() {
  UNITY_BEGIN();
  RUN_TEST(debounce_keeps_the_first_stable_sample_and_rejects_bounce);
  RUN_TEST(release_candidate_before_hold_threshold_can_qualify_later);
  RUN_TEST(late_release_cannot_replace_or_repeat_the_hold);
  RUN_TEST(edge_timing_crosses_millis_rollover);
  RUN_TEST(game_waits_for_a_press_from_its_own_screen);
  RUN_TEST(exit_hold_consumes_its_release_before_gauge_navigation);
  RUN_TEST(stream_loss_needs_a_fresh_press_or_confirmed_exit_release);
  return UNITY_END();
}
