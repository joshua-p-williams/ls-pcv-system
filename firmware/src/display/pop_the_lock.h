#pragma once

#include <lvgl.h>

#include <cstdint>

#include "game/pop_the_lock_round.hpp"

namespace ls_pcv {
namespace display {

/// Qualified events dispatched by the application on the LVGL-owning task.
enum class PopTheLockInput { kPress, kRelease, kHold, kCancelPress };

/// Owns one LVGL game screen and its timer while the gauge is displaying it.
class PopTheLockScreen {
 public:
  /// Supply a bounded random draw and a context that stays valid while the game is open.
  PopTheLockScreen(game::PopTheLockRound::RandomBelow randomBelow, void* randomContext);
  PopTheLockScreen(const PopTheLockScreen&) = delete;
  PopTheLockScreen& operator=(const PopTheLockScreen&) = delete;

  /// Open a fresh game on the default display. The Gauge root must remain valid through close().
  /// Return false if the screen is already open or setup fails before it becomes active.
  bool open(lv_obj_t* gaugeScreen);

  /// Apply an input at its original millisecond timestamp. Return true to request exit on hold.
  bool handleInput(PopTheLockInput input, std::uint32_t eventAtMs);

  /// Stop the timer, restore Gauge if the game is active, and release the game widgets.
  /// Call on the LVGL-owning task before releasing this screen controller or the Gauge root.
  void close();

 private:
  /// Call the active screen controller from its LVGL timer.
  static void timerTick(lv_timer_t* timer);

  /// Update only the widgets affected by the round since the previous draw.
  void render(std::uint32_t nowMs);

  game::PopTheLockRound round_;
  lv_obj_t* screen_ = nullptr;
  lv_obj_t* gaugeScreen_ = nullptr;
  lv_timer_t* timer_ = nullptr;
  lv_obj_t* track_ = nullptr;
  lv_obj_t* target_ = nullptr;
  lv_obj_t* indicator_ = nullptr;
  lv_obj_t* streakLabel_ = nullptr;
  lv_obj_t* subtitleLabel_ = nullptr;
  char streakText_[11]{};  // Ten decimal digits and the terminating null for uint32_t.
  game::PopTheLockView lastView_{};
  bool hasRendered_ = false;
};

}  // namespace display
}  // namespace ls_pcv
