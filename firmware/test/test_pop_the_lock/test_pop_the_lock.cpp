#include <unity.h>

#include <cstdint>
#include <cstdlib>
#include <limits>

#include "game/pop_the_lock_round.hpp"

using ls_pcv::game::PopTheLockPhase;
using ls_pcv::game::PopTheLockRound;

namespace {

/// Provide repeatable draws and capture the requested exclusive upper bound.
struct ScriptedRandom {
  std::uint32_t draw = 0;
  std::uint32_t lastUpperBound = 0;

  /// Return the test's selected draw after checking that it fits the requested range.
  static std::uint32_t next(void* context, std::uint32_t upperBound) {
    auto& random = *static_cast<ScriptedRandom*>(context);
    random.lastUpperBound = upperBound;
    TEST_ASSERT_LESS_THAN_UINT32(upperBound, random.draw);
    return random.draw;
  }
};

/// Check time-based movement and clockwise wrap before the first hit.
void sweep_advances_at_constant_speed_and_wraps() {
  ScriptedRandom random;
  random.draw = 359;
  PopTheLockRound round(ScriptedRandom::next, &random);
  round.start(100);

  TEST_ASSERT_EQUAL_UINT32(360, random.lastUpperBound);
  TEST_ASSERT_EQUAL_INT32(359000, round.snapshot(100).targetCenterMillidegrees);
  TEST_ASSERT_EQUAL_INT32(15000, round.snapshot(200).indicatorMillidegrees);
  TEST_ASSERT_EQUAL_INT32(359850, round.snapshot(2499).indicatorMillidegrees);
  TEST_ASSERT_EQUAL_INT32(0, round.snapshot(2500).indicatorMillidegrees);
  TEST_ASSERT_EQUAL_INT32(150, round.snapshot(2501).indicatorMillidegrees);
}

/// An earlier hit remains valid when delivery is late and release is outside the target.
void hit_uses_press_time_and_reverses_at_the_current_angle() {
  ScriptedRandom random;
  random.draw = 358;
  PopTheLockRound round(ScriptedRandom::next, &random);
  round.start(1000);
  random.draw = 0;

  TEST_ASSERT_EQUAL_INT32(75000, round.snapshot(1500).indicatorMillidegrees);
  round.press(1000);
  TEST_ASSERT_EQUAL_UINT32(0, round.snapshot(1500).streak);
  round.release(1060, 1500);

  const auto hit = round.snapshot(1500);
  TEST_ASSERT_EQUAL_UINT32(1, hit.streak);
  TEST_ASSERT_EQUAL_INT32(75000, hit.indicatorMillidegrees);
  TEST_ASSERT_EQUAL_INT32(-162, hit.velocityDegreesPerSecond);
  TEST_ASSERT_EQUAL_INT32(165000, hit.targetCenterMillidegrees);
  TEST_ASSERT_EQUAL_INT32(356754, round.snapshot(1983).indicatorMillidegrees);
  TEST_ASSERT_EQUAL_UINT32(181, random.lastUpperBound);
}

/// The first target accepts contact on either side and rejects angles beyond forgiveness.
void overlap_includes_both_boundaries_and_rounded_caps() {
  // A 42° green segment and 6° marker at 35° have 24° of combined half-width.
  // Two rounded caps add about 5°, and forgiveness brings the hit radius to 32°.
  const std::uint32_t pressTimesMs[] = {19, 20, 446, 447};
  const std::uint32_t expectedStreaks[] = {0, 1, 1, 0};
  for (unsigned index = 0; index < 4; ++index) {
    ScriptedRandom random;
    random.draw = 35;
    PopTheLockRound round(ScriptedRandom::next, &random);
    round.start(0);
    round.press(pressTimesMs[index]);
    round.release(pressTimesMs[index] + 50, pressTimesMs[index] + 50);
    TEST_ASSERT_EQUAL_UINT32(expectedStreaks[index], round.snapshot(500).streak);
  }
}

/// A marker can touch a wrapped target near its far edge with its center outside green.
void overlap_can_score_across_zero_without_center_inside_target() {
  ScriptedRandom random;
  random.draw = 358;
  PopTheLockRound round(ScriptedRandom::next, &random);
  round.start(0);
  random.draw = 0;

  // The marker center is 26.4°, 28.4° from the target center across 0°.
  // Its rounded end reaches the target, although the unrounded segments have a gap.
  round.press(176);
  round.release(210, 210);
  TEST_ASSERT_EQUAL_UINT32(1, round.snapshot(210).streak);
}

/// Repeated hits reach and retain the difficulty bounds in both directions.
void difficulty_saturates_and_targets_are_at_least_a_quarter_turn_away() {
  ScriptedRandom random;
  PopTheLockRound round(ScriptedRandom::next, &random);
  round.start(0);
  std::uint32_t pressAtMs = 0;
  for (std::uint32_t streak = 1; streak <= 16; ++streak) {
    const auto before = round.snapshot(pressAtMs);
    random.draw = streak % 2 == 0 ? 0 : 180;
    round.press(pressAtMs);
    const std::uint32_t releaseAtMs = pressAtMs + 50;
    round.release(releaseAtMs, releaseAtMs);
    const auto after = round.snapshot(releaseAtMs);

    TEST_ASSERT_EQUAL_UINT32(streak, after.streak);
    TEST_ASSERT_TRUE(before.velocityDegreesPerSecond * after.velocityDegreesPerSecond < 0);
    TEST_ASSERT_TRUE(std::abs(after.velocityDegreesPerSecond) >=
                     std::abs(before.velocityDegreesPerSecond));
    TEST_ASSERT_TRUE(after.targetWidthDegrees <= before.targetWidthDegrees);
    const std::int32_t targetOffset = (after.targetCenterMillidegrees - after.indicatorMillidegrees +
                                       360000) % 360000;
    TEST_ASSERT_EQUAL_INT32(streak % 2 == 0 ? 90000 : 270000, targetOffset);

    // These alternating draws always put the target 90° ahead of the new direction.
    pressAtMs = releaseAtMs + 90000 / std::abs(after.velocityDegreesPerSecond);
  }
  const auto final = round.snapshot(pressAtMs);
  TEST_ASSERT_EQUAL_INT32(270, final.velocityDegreesPerSecond);
  TEST_ASSERT_EQUAL_INT32(20, final.targetWidthDegrees);
}

/// Show a brief flash and retain the score and frozen angle after it expires.
void miss_freezes_the_sweep_and_retains_final_streak() {
  ScriptedRandom random;
  PopTheLockRound round(ScriptedRandom::next, &random);
  round.start(0);
  round.press(0);
  round.release(50, 50);
  round.press(60);
  round.release(100, 100);

  const auto flash = round.snapshot(100);
  TEST_ASSERT_TRUE(flash.phase == PopTheLockPhase::kMissFlash);
  TEST_ASSERT_EQUAL_UINT32(1, flash.streak);
  TEST_ASSERT_EQUAL_INT32(5880, flash.indicatorMillidegrees);
  TEST_ASSERT_EQUAL_INT32(0, flash.velocityDegreesPerSecond);
  TEST_ASSERT_TRUE(round.snapshot(279).phase == PopTheLockPhase::kMissFlash);
  const auto gameOver = round.snapshot(280);
  TEST_ASSERT_TRUE(gameOver.phase == PopTheLockPhase::kGameOver);
  TEST_ASSERT_EQUAL_UINT32(flash.streak, gameOver.streak);
  TEST_ASSERT_EQUAL_INT32(flash.indicatorMillidegrees, gameOver.indicatorMillidegrees);
}

/// A miss still shows the scored angle if the marker enters the target while the button is down.
void miss_uses_press_angle_even_when_release_is_inside_target() {
  ScriptedRandom random;
  random.draw = 36;
  PopTheLockRound round(ScriptedRandom::next, &random);
  round.start(0);
  round.press(0);
  const auto beforeRelease = round.snapshot(240);
  TEST_ASSERT_EQUAL_INT32(beforeRelease.targetCenterMillidegrees, beforeRelease.indicatorMillidegrees);

  round.release(240, 280);
  const auto flash = round.snapshot(280);
  TEST_ASSERT_TRUE(flash.phase == PopTheLockPhase::kMissFlash);
  TEST_ASSERT_EQUAL_UINT32(0, flash.streak);
  TEST_ASSERT_EQUAL_INT32(0, flash.indicatorMillidegrees);
}

/// A qualified tap restarts with fresh geometry both during and after the flash.
void restart_clears_game_over_and_restores_initial_state() {
  const std::uint32_t restartPressTimesMs[] = {100, 300};
  for (std::uint32_t restartPressMs : restartPressTimesMs) {
    ScriptedRandom random;
    random.draw = 180;
    PopTheLockRound round(ScriptedRandom::next, &random);
    round.start(0);
    round.press(10);
    round.release(60, 60);
    round.snapshot(restartPressMs);
    random.draw = 100;
    round.press(restartPressMs);
    round.release(restartPressMs + 40, restartPressMs + 40);

    const auto restarted = round.snapshot(restartPressMs + 40);
    TEST_ASSERT_TRUE(restarted.phase == PopTheLockPhase::kPlaying);
    TEST_ASSERT_EQUAL_UINT32(0, restarted.streak);
    TEST_ASSERT_EQUAL_INT32(0, restarted.indicatorMillidegrees);
    TEST_ASSERT_EQUAL_INT32(150, restarted.velocityDegreesPerSecond);
    TEST_ASSERT_EQUAL_INT32(42, restarted.targetWidthDegrees);
    TEST_ASSERT_EQUAL_INT32(100000, restarted.targetCenterMillidegrees);
  }
}

/// A hold or lost sequence can cancel a pending score or restart exactly once.
void canceled_press_and_long_release_have_no_round_effect() {
  ScriptedRandom random;
  PopTheLockRound round(ScriptedRandom::next, &random);
  round.start(100);
  round.release(101, 101);
  round.press(110);
  round.cancelPress();
  round.release(150, 150);
  TEST_ASSERT_EQUAL_UINT32(0, round.snapshot(150).streak);
  round.press(160);
  round.release(2160, 2160);
  TEST_ASSERT_EQUAL_UINT32(0, round.snapshot(2160).streak);
  TEST_ASSERT_TRUE(round.snapshot(2160).phase == PopTheLockPhase::kPlaying);

  round.press(2160);
  round.release(2210, 2210);
  TEST_ASSERT_TRUE(round.snapshot(2220).phase == PopTheLockPhase::kMissFlash);
  round.press(2220);
  round.cancelPress();
  round.release(4240, 4240);
  TEST_ASSERT_TRUE(round.snapshot(4240).phase == PopTheLockPhase::kGameOver);
}

/// Sweep, release duration, and stale-input filtering work across millisecond rollover.
void sweep_and_button_timing_accept_millis_rollover() {
  ScriptedRandom random;
  random.draw = 10;
  PopTheLockRound round(ScriptedRandom::next, &random);
  const std::uint32_t startMs = std::numeric_limits<std::uint32_t>::max() - 20;
  round.start(startMs);
  round.press(startMs - 1);
  round.release(startMs + 2, startMs + 2);
  TEST_ASSERT_EQUAL_UINT32(0, round.snapshot(startMs + 2).streak);

  round.press(startMs + 10);
  TEST_ASSERT_EQUAL_INT32(6000, round.snapshot(19).indicatorMillidegrees);
  round.release(19, 29);
  TEST_ASSERT_EQUAL_UINT32(1, round.snapshot(29).streak);
  TEST_ASSERT_EQUAL_INT32(7500, round.snapshot(29).indicatorMillidegrees);
}

}  // namespace

/// Unity fixture hooks. Each test builds its own round and random source.
void setUp() {}
void tearDown() {}

/// Run the round model checks on the native host target.
int main() {
  UNITY_BEGIN();
  RUN_TEST(sweep_advances_at_constant_speed_and_wraps);
  RUN_TEST(hit_uses_press_time_and_reverses_at_the_current_angle);
  RUN_TEST(overlap_includes_both_boundaries_and_rounded_caps);
  RUN_TEST(overlap_can_score_across_zero_without_center_inside_target);
  RUN_TEST(difficulty_saturates_and_targets_are_at_least_a_quarter_turn_away);
  RUN_TEST(miss_freezes_the_sweep_and_retains_final_streak);
  RUN_TEST(miss_uses_press_angle_even_when_release_is_inside_target);
  RUN_TEST(restart_clears_game_over_and_restores_initial_state);
  RUN_TEST(canceled_press_and_long_release_have_no_round_effect);
  RUN_TEST(sweep_and_button_timing_accept_millis_rollover);
  return UNITY_END();
}
