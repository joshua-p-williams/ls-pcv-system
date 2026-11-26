#pragma once

#include <cstdint>

namespace ls_pcv {
namespace board {
namespace common {

/// W01 ADDR_GND selects the ADS1115's 7-bit 0x48 address candidate.
constexpr std::uint8_t kAds1115Address = 0x48;
/// Shared I2C rate used by the ADS1115 and both controller profiles.
constexpr std::uint32_t kI2cFrequencyHz = 100000;
/// Bound each ESP32 Wire transaction so a missing module cannot stall a task.
constexpr std::uint16_t kI2cTransactionTimeoutMs = 10;

}  // namespace common
}  // namespace board
}  // namespace ls_pcv
