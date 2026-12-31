#pragma once

#include <cstdint>

namespace ls_pcv {
namespace game {

/// Shared ring geometry for drawing the segments and judging their visible overlap.
struct PopTheLockGeometry {
  static constexpr std::int32_t kRingDiameterPx = 216;
  static constexpr std::int32_t kStrokeWidthPx = 9;
  static constexpr std::int32_t kIndicatorWidthDegrees = 6;
  // Each rounded cap extends about 2.5 degrees: asin(4.5 px / 103.5 px).
  // Opposing caps on the marker and target can both contribute to contact.
  static constexpr std::int32_t kRoundedOverlapMillidegrees = 5000;
};

/// Selects which round feedback the screen should draw.
enum class PopTheLockPhase { kPlaying, kMissFlash, kGameOver };

/// Drawing state at one instant. Angles are clockwise from 3 o'clock.
struct PopTheLockView {
  PopTheLockPhase phase;
  std::uint32_t streak;
  std::int32_t indicatorMillidegrees;
  std::int32_t targetCenterMillidegrees;
  std::int32_t targetWidthDegrees;
  std::int32_t velocityDegreesPerSecond;
};

/// Runs one Pop the Lock session using caller-supplied time and random draws.
class PopTheLockRound {
 public:
  /// Supplies a random integer in [0, exclusiveUpperBound) using caller-owned state.
  using RandomBelow = std::uint32_t (*)(void* context, std::uint32_t exclusiveUpperBound);

  /// Store the required random callback and its context for the lifetime of this round.
  PopTheLockRound(RandomBelow randomBelow, void* randomContext);

  /// Start a fresh game at nowMs, before reading or sending input to the round.
  void start(std::uint32_t nowMs);

  /// Save the tentative result for the qualified press at pressedAtMs.
  void press(std::uint32_t pressedAtMs);

  /// Commit a matched short release using its edge time and the time of application.
  void release(std::uint32_t releasedAtMs, std::uint32_t nowMs);

  /// Discard the tentative action on a hold or a lost input sequence.
  void cancelPress();

  /// Read the current drawing state and clear an expired miss flash.
  PopTheLockView snapshot(std::uint32_t nowMs);

 private:
  enum class PendingPress { kNone, kHit, kMiss, kRestart };

  /// Evaluate the sweep at an event or draw time without stepping the round forward.
  std::int32_t indicatorAt(std::uint32_t atMs) const;

  /// Apply a hit at the current sweep position, preserving continuity as it reverses.
  void hit(std::uint32_t nowMs);

  RandomBelow randomBelow_;
  void* randomContext_;
  std::uint32_t streak_ = 0;
  std::uint32_t referenceAtMs_ = 0;
  std::int32_t referenceAngleMillidegrees_ = 0;
  std::int32_t targetCenterMillidegrees_ = 0;
  std::int32_t targetWidthDegrees_ = 0;
  std::int32_t velocityDegreesPerSecond_ = 0;
  PopTheLockPhase phase_ = PopTheLockPhase::kPlaying;
  PendingPress pending_ = PendingPress::kNone;
  std::uint32_t pressedAtMs_ = 0;
  std::int32_t pressedAngleMillidegrees_ = 0;
};

}  // namespace game
}  // namespace ls_pcv
