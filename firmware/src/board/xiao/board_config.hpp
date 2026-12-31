#pragma once

#include <cstdint>

namespace ls_pcv {
namespace board {
namespace xiao {

/// GPIO assignments for the XIAO ESP32-S3 based on the approved project
/// crosswalk. The D aliases are documented there; firmware uses GPIO numbers.
struct Pins final {
  /// P02 D3: multifunction button input, connected to ground on press.
  static constexpr std::uint8_t kButtonPin = 4;
  /// P02 D4/D5: I2C bus to the low-voltage side of the translator.
  static constexpr std::uint8_t kI2cSdaPin = 5;
  static constexpr std::uint8_t kI2cSclPin = 6;
  /// P02 SPI/control mapping for the GC9A01 display.
  static constexpr std::uint8_t kDisplayDcPin = 1;
  static constexpr std::uint8_t kDisplayResetPin = 2;
  static constexpr std::uint8_t kDisplayChipSelectPin = 8;
  static constexpr std::uint8_t kDisplayMosiPin = 9;
  static constexpr std::uint8_t kDisplayClockPin = 7;
};

}  // namespace xiao
}  // namespace board
}  // namespace ls_pcv
