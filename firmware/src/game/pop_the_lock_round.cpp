#include "game/pop_the_lock_round.hpp"

#include <algorithm>
#include <cstdlib>
#include <limits>

namespace ls_pcv {
namespace game {
namespace {

constexpr std::int32_t kMillidegreesPerDegree = 1000;
constexpr std::int32_t kTurnMillidegrees = 360 * kMillidegreesPerDegree;
constexpr std::int32_t kInitialVelocityDegreesPerSecond = 150;
constexpr std::int32_t kVelocityStepDegreesPerSecond = 12;
constexpr std::int32_t kMaxSpeedDegreesPerSecond = 270;
constexpr std::int32_t kInitialTargetWidthDegrees = 42;
constexpr std::int32_t kTargetWidthStepDegrees = 2;
constexpr std::int32_t kMinTargetWidthDegrees = 20;
constexpr std::int32_t kForgivenessMillidegrees = 3 * kMillidegreesPerDegree;
constexpr std::uint32_t kHoldDurationMs = 2000;
constexpr std::uint32_t kFlashDurationMs = 180;

/// Normalize either sweep direction into [0, 360000) millidegrees.
std::int32_t wrapAngle(std::int64_t angleMillidegrees) {
  const auto remainder = static_cast<std::int32_t>(angleMillidegrees % kTurnMillidegrees);
  return remainder < 0 ? remainder + kTurnMillidegrees : remainder;
}

/// Return the smaller distance around the circle between two normalized angles.
std::int32_t circularDistance(std::int32_t firstMillidegrees, std::int32_t secondMillidegrees) {
  const std::int32_t direct = std::abs(firstMillidegrees - secondMillidegrees);
  return std::min(direct, kTurnMillidegrees - direct);
}

}  // namespace

PopTheLockRound::PopTheLockRound(RandomBelow randomBelow, void* randomContext)
    : randomBelow_(randomBelow), randomContext_(randomContext) {}

void PopTheLockRound::start(std::uint32_t nowMs) {
  streak_ = 0;
  referenceAtMs_ = nowMs;
  referenceAngleMillidegrees_ = 0;
  targetCenterMillidegrees_ = static_cast<std::int32_t>(randomBelow_(randomContext_, 360)) *
                             kMillidegreesPerDegree;
  targetWidthDegrees_ = kInitialTargetWidthDegrees;
  velocityDegreesPerSecond_ = kInitialVelocityDegreesPerSecond;
  phase_ = PopTheLockPhase::kPlaying;
  cancelPress();
}

std::int32_t PopTheLockRound::indicatorAt(std::uint32_t atMs) const {
  const std::uint32_t elapsedMs = atMs - referenceAtMs_;
  // Degrees per second times milliseconds gives millidegrees directly.
  const auto sweptMillidegrees = static_cast<std::int64_t>(velocityDegreesPerSecond_) * elapsedMs;
  return wrapAngle(referenceAngleMillidegrees_ + sweptMillidegrees);
}

void PopTheLockRound::press(std::uint32_t pressedAtMs) {
  // Half-range ordering rejects input from before the current sweep or miss,
  // including input queued on the other side of a millisecond rollover.
  if (pending_ != PendingPress::kNone || pressedAtMs - referenceAtMs_ >= 0x80000000u) return;

  pressedAtMs_ = pressedAtMs;
  if (phase_ != PopTheLockPhase::kPlaying) {
    pending_ = PendingPress::kRestart;
    return;
  }

  // The visible segments meet when their center distance reaches the sum of
  // their half-widths and the reach of their two opposing caps.
  const std::int32_t hitRadiusMillidegrees =
      (targetWidthDegrees_ + PopTheLockGeometry::kIndicatorWidthDegrees) *
          (kMillidegreesPerDegree / 2) +
      PopTheLockGeometry::kRoundedOverlapMillidegrees + kForgivenessMillidegrees;
  pressedAngleMillidegrees_ = indicatorAt(pressedAtMs);
  const std::int32_t distance = circularDistance(pressedAngleMillidegrees_, targetCenterMillidegrees_);
  pending_ = distance <= hitRadiusMillidegrees ? PendingPress::kHit : PendingPress::kMiss;
}

void PopTheLockRound::release(std::uint32_t releasedAtMs, std::uint32_t nowMs) {
  const PendingPress action = pending_;
  cancelPress();
  if (releasedAtMs - pressedAtMs_ >= kHoldDurationMs) return;

  switch (action) {
    case PendingPress::kNone:
      break;
    case PendingPress::kHit:
      hit(nowMs);
      break;
    case PendingPress::kMiss:
      // Release resolves the tap, but the frozen marker should explain the angle scored on press.
      referenceAngleMillidegrees_ = pressedAngleMillidegrees_;
      referenceAtMs_ = nowMs;
      velocityDegreesPerSecond_ = 0;
      phase_ = PopTheLockPhase::kMissFlash;
      break;
    case PendingPress::kRestart:
      start(nowMs);
      break;
  }
}

void PopTheLockRound::cancelPress() {
  pending_ = PendingPress::kNone;
}

void PopTheLockRound::hit(std::uint32_t nowMs) {
  if (streak_ < std::numeric_limits<std::uint32_t>::max()) ++streak_;
  referenceAngleMillidegrees_ = indicatorAt(nowMs);
  referenceAtMs_ = nowMs;
  const std::int32_t nextSpeed = std::min(std::abs(velocityDegreesPerSecond_) +
                                            kVelocityStepDegreesPerSecond,
                                        kMaxSpeedDegreesPerSecond);
  velocityDegreesPerSecond_ = velocityDegreesPerSecond_ > 0 ? -nextSpeed : nextSpeed;
  targetWidthDegrees_ = std::max(targetWidthDegrees_ - kTargetWidthStepDegrees,
                                 kMinTargetWidthDegrees);

  // The inclusive 90°–270° offset range is at least a quarter turn away
  // in either direction, regardless of the sweep direction or where 0° lies.
  const auto offsetDegrees = 90 + static_cast<std::int32_t>(randomBelow_(randomContext_, 181));
  targetCenterMillidegrees_ = wrapAngle(referenceAngleMillidegrees_ +
                                      offsetDegrees * kMillidegreesPerDegree);
}

PopTheLockView PopTheLockRound::snapshot(std::uint32_t nowMs) {
  if (phase_ == PopTheLockPhase::kMissFlash && nowMs - referenceAtMs_ >= kFlashDurationMs) {
    phase_ = PopTheLockPhase::kGameOver;
  }
  return {phase_, streak_, indicatorAt(nowMs), targetCenterMillidegrees_, targetWidthDegrees_,
          velocityDegreesPerSecond_};
}

}  // namespace game
}  // namespace ls_pcv
