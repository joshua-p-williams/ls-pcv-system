#pragma once

// This is the single translation point from a PlatformIO target macro to a
// board pin map. A missing or contradictory selection must fail at compile
// time; silently choosing a board could energize the wrong physical GPIOs.
#if defined(LS_PCV_TARGET_N16R8) && defined(LS_PCV_TARGET_XIAO)
#error "Select exactly one firmware target: N16R8 or XIAO"
#elif defined(LS_PCV_TARGET_N16R8)
#include "board/n16r8/board_config.hpp"
namespace ls_pcv {
namespace board {
using ActivePins = n16r8::Pins;
constexpr const char* kActiveBoardName = "N16R8";
}  // namespace board
}  // namespace ls_pcv
#elif defined(LS_PCV_TARGET_XIAO)
#include "board/xiao/board_config.hpp"
namespace ls_pcv {
namespace board {
using ActivePins = xiao::Pins;
constexpr const char* kActiveBoardName = "XIAO ESP32-S3";
}  // namespace board
}  // namespace ls_pcv
#else
#error "No firmware target selected: define LS_PCV_TARGET_N16R8 or LS_PCV_TARGET_XIAO"
#endif
