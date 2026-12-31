#include "display/pop_the_lock.h"

#include <cstdio>

namespace ls_pcv {
namespace display {
namespace {

constexpr std::uint32_t kTimerPeriodMs = 33;
constexpr std::int32_t kMillidegreesPerDegree = 1000;
constexpr std::int32_t kFullTurnDegrees = 360;
constexpr std::uint32_t kTrackColor = 0x303236;
constexpr std::uint32_t kTargetColor = 0x52F65D;
constexpr std::uint32_t kIndicatorColor = 0xFF502E;
constexpr std::uint32_t kMissColor = 0xF42E3B;
constexpr std::uint32_t kTitleColor = 0x92959D;
constexpr std::uint32_t kSubtitleColor = 0xBCC0C8;

/// Create a non-interactive ring widget, with only its track or foreground arc visible.
lv_obj_t* createRing(lv_obj_t* parent, bool isTrack, std::uint32_t color) {
  lv_obj_t* arc = lv_arc_create(parent);
  if (arc == nullptr) return nullptr;

  const lv_part_t visiblePart = isTrack ? LV_PART_MAIN : LV_PART_INDICATOR;
  const lv_part_t hiddenPart = isTrack ? LV_PART_INDICATOR : LV_PART_MAIN;
  lv_obj_remove_style_all(arc);
  lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(arc, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_size(arc, game::PopTheLockGeometry::kRingDiameterPx,
                  game::PopTheLockGeometry::kRingDiameterPx);
  lv_obj_center(arc);
  lv_obj_set_style_arc_opa(arc, LV_OPA_TRANSP, hiddenPart);
  lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, visiblePart);
  lv_obj_set_style_arc_color(arc, lv_color_hex(color), visiblePart);
  lv_obj_set_style_arc_width(arc, game::PopTheLockGeometry::kStrokeWidthPx, visiblePart);
  lv_obj_set_style_arc_rounded(arc, !isTrack, visiblePart);
  if (isTrack) lv_arc_set_bg_angles(arc, 0, kFullTurnDegrees);
  return arc;
}

/// Create a centered label using a string whose storage outlives the widget.
lv_obj_t* createLabel(lv_obj_t* parent, const char* text, const lv_font_t* font,
                      std::uint32_t color, lv_align_t alignment, std::int32_t offsetPx) {
  lv_obj_t* label = lv_label_create(parent);
  if (label == nullptr) return nullptr;

  lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
  lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
  lv_label_set_text_static(label, text);
  lv_obj_align(label, alignment, 0, offsetPx);
  return label;
}

/// Round a normalized model angle to the whole degrees used by this LVGL build.
std::int32_t displayDegrees(std::int32_t angleMillidegrees) {
  return ((angleMillidegrees + kMillidegreesPerDegree / 2) / kMillidegreesPerDegree) %
         kFullTurnDegrees;
}

/// Set a foreground segment using wrapped endpoints in LVGL's clockwise convention.
void setSegment(lv_obj_t* arc, std::int32_t centerDegrees, std::int32_t widthDegrees) {
  const std::int32_t start = (centerDegrees + kFullTurnDegrees - widthDegrees / 2) % kFullTurnDegrees;
  const std::int32_t end = (start + widthDegrees) % kFullTurnDegrees;
  const std::int32_t clockwiseChange =
      (start + kFullTurnDegrees - lv_arc_get_angle_start(arc)) % kFullTurnDegrees;
  // LVGL invalidates after each endpoint setter. Move the leading end first so
  // a step wider than the old segment does not momentarily create a nearly full ring.
  if (clockwiseChange > kFullTurnDegrees / 2) {
    lv_arc_set_start_angle(arc, start);
    lv_arc_set_end_angle(arc, end);
  } else {
    lv_arc_set_angles(arc, start, end);
  }
}

}  // namespace

PopTheLockScreen::PopTheLockScreen(game::PopTheLockRound::RandomBelow randomBelow,
                                   void* randomContext)
    : round_(randomBelow, randomContext) {}

bool PopTheLockScreen::open(lv_obj_t* gaugeScreen) {
  lv_display_t* display = lv_display_get_default();
  if (screen_ != nullptr || display == nullptr || gaugeScreen == nullptr ||
      !lv_obj_is_valid(gaugeScreen) || lv_obj_get_parent(gaugeScreen) != nullptr ||
      lv_obj_get_display(gaugeScreen) != display) {
    return false;
  }

  screen_ = lv_obj_create(nullptr);
  if (screen_ == nullptr) return false;
  gaugeScreen_ = gaugeScreen;
  lv_obj_remove_style_all(screen_);
  lv_obj_remove_flag(screen_, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(screen_, lv_color_black(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(screen_, LV_OPA_COVER, LV_PART_MAIN);

  track_ = createRing(screen_, true, kTrackColor);
  target_ = createRing(screen_, false, kTargetColor);
  indicator_ = createRing(screen_, false, kIndicatorColor);
  lv_obj_t* title = createLabel(screen_, "POP THE LOCK", &lv_font_montserrat_14,
                               kTitleColor, LV_ALIGN_TOP_MID, 42);
  streakLabel_ = createLabel(screen_, streakText_, &lv_font_montserrat_32,
                             0xFFFFFF, LV_ALIGN_CENTER, -4);
  subtitleLabel_ = createLabel(screen_, "TAP ON GREEN", &lv_font_montserrat_14,
                               kSubtitleColor, LV_ALIGN_CENTER, 31);
  if (track_ == nullptr || target_ == nullptr || indicator_ == nullptr || title == nullptr ||
      streakLabel_ == nullptr || subtitleLabel_ == nullptr) {
    close();
    return false;
  }

  timer_ = lv_timer_create(timerTick, kTimerPeriodMs, this);
  if (timer_ == nullptr) {
    close();
    return false;
  }

  const std::uint32_t nowMs = lv_tick_get();
  round_.start(nowMs);
  render(nowMs);
  lv_screen_load(screen_);
  return true;
}

bool PopTheLockScreen::handleInput(PopTheLockInput input, std::uint32_t eventAtMs) {
  if (timer_ == nullptr) return false;

  switch (input) {
    case PopTheLockInput::kPress:
      round_.press(eventAtMs);
      break;
    case PopTheLockInput::kRelease: {
      const std::uint32_t nowMs = lv_tick_get();
      round_.release(eventAtMs, nowMs);
      render(nowMs);
      break;
    }
    case PopTheLockInput::kHold:
      round_.cancelPress();
      return true;
    case PopTheLockInput::kCancelPress:
      round_.cancelPress();
      break;
  }
  return false;
}

void PopTheLockScreen::close() {
  if (screen_ == nullptr) return;

  if (timer_ != nullptr) {
    lv_timer_delete(timer_);
    timer_ = nullptr;
  }
  if (lv_screen_active() == screen_) lv_screen_load(gaugeScreen_);
  // The root owns all its widgets. Delete it only after it is off the display.
  lv_obj_delete(screen_);
  screen_ = nullptr;
  gaugeScreen_ = nullptr;
  track_ = nullptr;
  target_ = nullptr;
  indicator_ = nullptr;
  streakLabel_ = nullptr;
  subtitleLabel_ = nullptr;
  hasRendered_ = false;
}

void PopTheLockScreen::timerTick(lv_timer_t* timer) {
  auto* screen = static_cast<PopTheLockScreen*>(lv_timer_get_user_data(timer));
  screen->render(lv_tick_get());
}

void PopTheLockScreen::render(std::uint32_t nowMs) {
  const game::PopTheLockView view = round_.snapshot(nowMs);
  const std::int32_t indicatorDegrees = displayDegrees(view.indicatorMillidegrees);
  if (!hasRendered_ || indicatorDegrees != displayDegrees(lastView_.indicatorMillidegrees)) {
    setSegment(indicator_, indicatorDegrees, game::PopTheLockGeometry::kIndicatorWidthDegrees);
  }
  if (!hasRendered_ || view.targetCenterMillidegrees != lastView_.targetCenterMillidegrees ||
      view.targetWidthDegrees != lastView_.targetWidthDegrees) {
    setSegment(target_, displayDegrees(view.targetCenterMillidegrees), view.targetWidthDegrees);
  }
  if (!hasRendered_ || view.streak != lastView_.streak) {
    std::snprintf(streakText_, sizeof(streakText_), "%lu", static_cast<unsigned long>(view.streak));
    lv_label_set_text_static(streakLabel_, streakText_);
  }
  if (!hasRendered_ || view.phase != lastView_.phase) {
    const bool playing = view.phase == game::PopTheLockPhase::kPlaying;
    const bool flashing = view.phase == game::PopTheLockPhase::kMissFlash;
    lv_obj_set_style_arc_color(track_, lv_color_hex(flashing ? kMissColor : kTrackColor), LV_PART_MAIN);
    lv_label_set_text_static(subtitleLabel_, playing ? "TAP ON GREEN" : "GAME OVER  /  TAP TO RETRY");
  }
  lastView_ = view;
  hasRendered_ = true;
}

}  // namespace display
}  // namespace ls_pcv
