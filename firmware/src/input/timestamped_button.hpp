#pragma once

#include <cstdint>

namespace ls_pcv {
namespace input {

/// A qualified physical button transition, independent of click recognition.
enum class ButtonEdge { kNone, kPress, kRelease, kHold };

struct TimestampedButtonEvent {
  ButtonEdge edge = ButtonEdge::kNone;
  std::uint32_t atMs = 0;
};

/// Qualifies edges using elapsed time while retaining the first stable sample's timestamp.
class TimestampedButton {
 public:
  /// Configure stability and hold intervals in milliseconds. The switch starts released.
  TimestampedButton(std::uint32_t debounceMs, std::uint32_t holdMs)
      : debounceMs_(debounceMs), holdMs_(holdMs) {}

  /// Poll once with the sampled GPIO level translated to pressed/released.
  TimestampedButtonEvent sample(bool pressed, std::uint32_t nowMs) {
    if (pressed != sampledPressed_) {
      sampledPressed_ = pressed;
      changedAtMs_ = nowMs;
    }

    // An apparent release before the deadline must either qualify or bounce
    // back before we emit a hold. A late release follows the hold on a later poll.
    const std::uint32_t heldUntilMs = sampledPressed_ ? nowMs : changedAtMs_;
    if (stablePressed_ && !holdSent_ && heldUntilMs - pressedAtMs_ >= holdMs_) {
      holdSent_ = true;
      return {ButtonEdge::kHold, pressedAtMs_ + holdMs_};
    }

    if (stablePressed_ == sampledPressed_ || nowMs - changedAtMs_ < debounceMs_) return {};

    stablePressed_ = sampledPressed_;
    if (stablePressed_) {
      pressedAtMs_ = changedAtMs_;
      holdSent_ = false;
      return {ButtonEdge::kPress, pressedAtMs_};
    }
    return {ButtonEdge::kRelease, changedAtMs_};
  }

  /// A stable released level with no pending press can safely re-arm ordinary gestures.
  bool isReleased() const { return !stablePressed_ && !sampledPressed_; }

 private:
  const std::uint32_t debounceMs_;
  const std::uint32_t holdMs_;
  std::uint32_t changedAtMs_ = 0;
  std::uint32_t pressedAtMs_ = 0;
  bool sampledPressed_ = false;
  bool stablePressed_ = false;
  bool holdSent_ = false;
};

/// Tracks which press sequences belong to the game on the application loop.
class GameButtonHandoff {
 public:
  /// Arm the game for a new press timestamped at or after screen entry.
  void start(std::uint32_t openedAtMs) {
    openedAtMs_ = openedAtMs;
    state_ = State::kPlaying;
  }

  /// Filter queued edges by the current mode and the state of the accepted press.
  ButtonEdge route(TimestampedButtonEvent event) {
    switch (state_) {
      case State::kGauge:
        break;
      case State::kPlaying:
        if (event.edge == ButtonEdge::kPress && event.atMs - openedAtMs_ < 0x80000000u) {
          state_ = State::kPressed;
          return event.edge;
        }
        break;
      case State::kPressed:
        if (event.edge == ButtonEdge::kRelease) {
          state_ = State::kPlaying;
          return event.edge;
        }
        if (event.edge == ButtonEdge::kHold) {
          state_ = State::kAwaitingExitRelease;
          return event.edge;
        }
        break;
      case State::kAwaitingExitRelease:
        if (event.edge == ButtonEdge::kRelease) state_ = State::kGauge;
        break;
    }
    return ButtonEdge::kNone;
  }

  /// Forget a pending play action when edges may have gone missing.
  void discardPending() {
    if (state_ == State::kPressed) state_ = State::kPlaying;
  }

  /// Accept the poller's confirmation that it re-armed at a released level.
  void resynchronize() {
    if (state_ == State::kAwaitingExitRelease) state_ = State::kGauge;
  }

  /// Test whether normal gauge gestures can reach the application.
  bool allowsGaugeGestures() const { return state_ == State::kGauge; }

  /// Test whether the game still owns the display, even while awaiting a tap release.
  bool isPlaying() const { return state_ == State::kPlaying || state_ == State::kPressed; }

 private:
  enum class State { kGauge, kPlaying, kPressed, kAwaitingExitRelease };

  std::uint32_t openedAtMs_ = 0;
  State state_ = State::kGauge;
};

}  // namespace input
}  // namespace ls_pcv
