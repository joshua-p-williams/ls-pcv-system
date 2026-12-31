#pragma once

#include <cstdint>

namespace ls_pcv {
namespace board {
namespace n16r8 {

/// GPIO assignments for the N16R8 bench carrier. These map W01 nets to the
/// controller pins; shared peripheral settings live in board/common.
struct Pins final {
  /// W01 Q14 N16R8 button input GPIO, connected to ground on press.
  static constexpr std::uint8_t kButtonPin = 6;

  /// W01 Q14 I2C mapping through the translator's LV side. This is the
  /// documented bench assignment; electrical operation is verified separately.
  static constexpr std::uint8_t kI2cSdaPin = 8;
  static constexpr std::uint8_t kI2cSclPin = 9;

  /// W01 SPI/control connections for the GC9A01 module.
  static constexpr std::uint8_t kDisplayDcPin = 4;
  static constexpr std::uint8_t kDisplayResetPin = 5;
  static constexpr std::uint8_t kDisplayChipSelectPin = 10;
  static constexpr std::uint8_t kDisplayMosiPin = 11;
  static constexpr std::uint8_t kDisplayClockPin = 12;
};

}  // namespace n16r8
}  // namespace board
}  // namespace ls_pcv
